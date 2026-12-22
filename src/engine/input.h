/*
 * input.h - keyboard state.
 *
 * Two questions a game asks about a key:
 *   input_key_down()    "is it held right now?"       -> walking
 *   input_key_pressed() "did it go down just now?"    -> talking, menus
 *
 * To answer the second one we remember the state from the previous update
 * and compare: pressed = down now AND not down before.
 *
 * Keys are SDL "scancodes": physical key positions, so WASD stays in the
 * same place on AZERTY or other keyboard layouts.
 */
#ifndef INPUT_H
#define INPUT_H

#include <SDL_events.h>
#include <SDL_scancode.h>
#include <stdbool.h>

void input_handle_event(const SDL_Event *event);  /* called by the engine */
void input_end_update(void);                      /* called by the engine */

bool input_key_down(SDL_Scancode key);
bool input_key_pressed(SDL_Scancode key);
bool input_key_released(SDL_Scancode key);

#endif
