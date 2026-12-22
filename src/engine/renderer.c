#include "renderer.h"
#include "gl.h"
#include <stddef.h>
#include <stdio.h>

#define MAX_QUADS 4096  /* sprites per batch before we must flush */

/* One corner of a sprite, as the GPU sees it. */
typedef struct {
    float x, y;        /* position in world pixels   */
    float u, v;        /* texture coordinate (0..1)  */
    float r, g, b, a;  /* tint color                 */
} Vertex;

/*
 * Shaders are small programs that run on the GPU, written in GLSL.
 *
 * The VERTEX shader runs once per corner. It converts world pixels into
 * OpenGL's "clip space" (-1..1 on both axes) using a projection matrix.
 *
 * The FRAGMENT shader runs once per screen pixel covered by a triangle. It
 * reads the texture color and multiplies it by the tint.
 */
static const char *VERTEX_SHADER =
    "#version 330 core\n"
    "layout(location = 0) in vec2 a_pos;\n"
    "layout(location = 1) in vec2 a_uv;\n"
    "layout(location = 2) in vec4 a_color;\n"
    "uniform mat4 u_projection;\n"
    "out vec2 v_uv;\n"
    "out vec4 v_color;\n"
    "void main() {\n"
    "    v_uv = a_uv;\n"
    "    v_color = a_color;\n"
    "    gl_Position = u_projection * vec4(a_pos, 0.0, 1.0);\n"
    "}\n";

static const char *FRAGMENT_SHADER =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "in vec4 v_color;\n"
    "uniform sampler2D u_texture;\n"
    "out vec4 frag_color;\n"
    "void main() {\n"
    "    frag_color = texture(u_texture, v_uv) * v_color;\n"
    "}\n";

/* All renderer state lives in one struct, private to this file. */
static struct {
    GLuint shader;
    GLuint vao, vbo, ebo;
    GLint  u_projection;

    Vertex vertices[MAX_QUADS * 4];
    int    quad_count;
    GLuint batch_texture;   /* texture used by the quads in the batch */

    Texture white;          /* 1x1 white pixel, for plain rectangles */
    int virtual_w, virtual_h;
    Vec2 camera;
    int draw_calls, last_draw_calls;
} R;

/* ---- Shader helpers ---------------------------------------------------- */

static GLuint compile_shader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof log, NULL, log);
        fprintf(stderr, "shader compile error:\n%s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint create_shader_program(const char *vs_source, const char *fs_source)
{
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_source);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fs_source);
    if (!vs || !fs) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);  /* the program keeps its own copy */
    glDeleteShader(fs);

    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(program, sizeof log, NULL, log);
        fprintf(stderr, "shader link error:\n%s\n", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

/* ---- Projection -------------------------------------------------------- */

/* An orthographic projection maps the visible world rectangle
 *   x: camera.x .. camera.x + virtual_w
 *   y: camera.y .. camera.y + virtual_h
 * onto OpenGL's -1..1 square. Y is flipped because OpenGL's Y points up
 * and ours points down. The 16 floats are a 4x4 matrix, column by column. */
static void upload_projection(void)
{
    float left = R.camera.x, right = R.camera.x + R.virtual_w;
    float top = R.camera.y, bottom = R.camera.y + R.virtual_h;

    float m[16] = { 0 };
    m[0]  = 2.0f / (right - left);
    m[5]  = 2.0f / (top - bottom);
    m[10] = -1.0f;
    m[12] = -(right + left) / (right - left);
    m[13] = -(top + bottom) / (top - bottom);
    m[15] = 1.0f;

    glUniformMatrix4fv(R.u_projection, 1, GL_FALSE, m);
}

/* ---- Batching ---------------------------------------------------------- */

static void flush(void)
{
    if (R.quad_count == 0) return;

    glBindTexture(GL_TEXTURE_2D, R.batch_texture);
    glBindBuffer(GL_ARRAY_BUFFER, R.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, R.quad_count * 4 * sizeof(Vertex), R.vertices);
    glDrawElements(GL_TRIANGLES, R.quad_count * 6, GL_UNSIGNED_INT, NULL);

    R.quad_count = 0;
    R.draw_calls++;
}

/* ---- Public API -------------------------------------------------------- */

bool renderer_init(int virtual_w, int virtual_h)
{
    R.virtual_w = virtual_w;
    R.virtual_h = virtual_h;

    R.shader = create_shader_program(VERTEX_SHADER, FRAGMENT_SHADER);
    if (!R.shader) return false;
    R.u_projection = glGetUniformLocation(R.shader, "u_projection");
    glUseProgram(R.shader);
    glUniform1i(glGetUniformLocation(R.shader, "u_texture"), 0);

    /* A VAO remembers how our vertex buffer is laid out. */
    glGenVertexArrays(1, &R.vao);
    glBindVertexArray(R.vao);

    /* VBO: the GPU-side copy of R.vertices, refilled every flush. */
    glGenBuffers(1, &R.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, R.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof R.vertices, NULL, GL_DYNAMIC_DRAW);

    /* Tell OpenGL where each shader input lives inside a Vertex. */
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, u));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, r));

    /* EBO (index buffer): each quad is 2 triangles sharing corners:
     *   0---1
     *   | / |    triangle A = 0,1,2   triangle B = 2,3,0
     *   3---2
     * The pattern never changes, so we fill it once here. */
    static GLuint indices[MAX_QUADS * 6];
    for (GLuint i = 0; i < MAX_QUADS; i++) {
        indices[i * 6 + 0] = i * 4 + 0;
        indices[i * 6 + 1] = i * 4 + 1;
        indices[i * 6 + 2] = i * 4 + 2;
        indices[i * 6 + 3] = i * 4 + 2;
        indices[i * 6 + 4] = i * 4 + 3;
        indices[i * 6 + 5] = i * 4 + 0;
    }
    glGenBuffers(1, &R.ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, R.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof indices, indices, GL_STATIC_DRAW);

    /* Alpha blending, so transparent pixels in PNGs are see-through. */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned char white_pixel[4] = { 255, 255, 255, 255 };
    R.white = texture_from_pixels(white_pixel, 1, 1);
    return true;
}

void renderer_shutdown(void)
{
    texture_free(&R.white);
    glDeleteBuffers(1, &R.vbo);
    glDeleteBuffers(1, &R.ebo);
    glDeleteVertexArrays(1, &R.vao);
    glDeleteProgram(R.shader);
}

void renderer_begin(int window_w, int window_h)
{
    /* Clear the whole window to black (this becomes the letterbox bars). */
    glViewport(0, 0, window_w, window_h);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    /* Biggest whole-number scale that fits, so every game pixel becomes an
     * identical NxN block. If the window is tiny, allow a fractional scale. */
    float scale_x = (float)window_w / R.virtual_w;
    float scale_y = (float)window_h / R.virtual_h;
    float scale = scale_x < scale_y ? scale_x : scale_y;
    if (scale >= 1.0f) scale = floorf(scale);

    int vp_w = (int)(R.virtual_w * scale);
    int vp_h = (int)(R.virtual_h * scale);
    glViewport((window_w - vp_w) / 2, (window_h - vp_h) / 2, vp_w, vp_h);

    glUseProgram(R.shader);
    glBindVertexArray(R.vao);
    glActiveTexture(GL_TEXTURE0);

    R.draw_calls = 0;
    R.camera = vec2(0, 0);
    upload_projection();
}

void renderer_end(void)
{
    flush();
    R.last_draw_calls = R.draw_calls;
}

void renderer_set_camera(Vec2 top_left)
{
    flush();  /* sprites already batched were meant for the old camera */
    /* Snap to whole pixels: a camera at x = 10.4 would make pixel art
     * shimmer as every sprite lands between screen pixels. */
    R.camera = vec2(floorf(top_left.x), floorf(top_left.y));
    upload_projection();
}

Vec2 renderer_get_camera(void)    { return R.camera; }
int  renderer_virtual_width(void)  { return R.virtual_w; }
int  renderer_virtual_height(void) { return R.virtual_h; }
int  renderer_draw_calls(void)     { return R.last_draw_calls; }

void renderer_draw_sprite(const Texture *texture, Rect src, Rect dst, Color tint)
{
    if (texture->id != R.batch_texture || R.quad_count == MAX_QUADS) {
        flush();
        R.batch_texture = texture->id;
    }

    /* Texture coordinates go from 0 to 1 across the whole image. */
    float u0 = src.x / texture->width;
    float v0 = src.y / texture->height;
    float u1 = (src.x + src.w) / texture->width;
    float v1 = (src.y + src.h) / texture->height;

    float x0 = dst.x, y0 = dst.y;
    float x1 = dst.x + dst.w, y1 = dst.y + dst.h;

    Vertex *v = &R.vertices[R.quad_count * 4];
    v[0] = (Vertex){ x0, y0, u0, v0, tint.r, tint.g, tint.b, tint.a };  /* top-left     */
    v[1] = (Vertex){ x1, y0, u1, v0, tint.r, tint.g, tint.b, tint.a };  /* top-right    */
    v[2] = (Vertex){ x1, y1, u1, v1, tint.r, tint.g, tint.b, tint.a };  /* bottom-right */
    v[3] = (Vertex){ x0, y1, u0, v1, tint.r, tint.g, tint.b, tint.a };  /* bottom-left  */
    R.quad_count++;
}

void renderer_draw_rect(Rect dst, Color color)
{
    renderer_draw_sprite(&R.white, rect(0, 0, 1, 1), dst, color);
}

void renderer_draw_rect_outline(Rect r, float t, Color color)
{
    renderer_draw_rect(rect(r.x, r.y, r.w, t), color);                 /* top    */
    renderer_draw_rect(rect(r.x, r.y + r.h - t, r.w, t), color);       /* bottom */
    renderer_draw_rect(rect(r.x, r.y + t, t, r.h - 2 * t), color);     /* left   */
    renderer_draw_rect(rect(r.x + r.w - t, r.y + t, t, r.h - 2 * t), color); /* right */
}
