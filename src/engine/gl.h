/*
 * gl.h - one place to include OpenGL.
 *
 * OpenGL functions newer than version 1.1 (shaders, buffers, VAOs...) are not
 * always available as normal C functions. On Linux with Mesa they are, as
 * long as we ask for their prototypes with GL_GLEXT_PROTOTYPES and link
 * with -lGL. That keeps things simple for learning.
 *
 * On Windows/macOS you would instead use a "loader" such as glad, which
 * looks up every function pointer at runtime. Only this file would change.
 */
#ifndef ENGINE_GL_H
#define ENGINE_GL_H

#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>

#endif
