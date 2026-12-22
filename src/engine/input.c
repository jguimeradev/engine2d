#include "input.h"
#include <string.h>

static bool keys_now[SDL_NUM_SCANCODES];
static bool keys_before[SDL_NUM_SCANCODES];

void input_handle_event(const SDL_Event *event)
{
    if (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) {
        SDL_Scancode key = event->key.keysym.scancode;
        if (key < SDL_NUM_SCANCODES)
            keys_now[key] = (event->type == SDL_KEYDOWN);
    }
}

/* Called after every game update. Copying "now" into "before" here (and not
 * once per frame) means a press is seen by exactly one update, even when a
 * frame runs zero or several updates. */
void input_end_update(void)
{
    memcpy(keys_before, keys_now, sizeof keys_now);
}

bool input_key_down(SDL_Scancode key)     { return keys_now[key]; }
bool input_key_pressed(SDL_Scancode key)  { return keys_now[key] && !keys_before[key]; }
bool input_key_released(SDL_Scancode key) { return !keys_now[key] && keys_before[key]; }
