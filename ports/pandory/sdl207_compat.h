/* Force-included for the Pandory DX: names newer than the device's SDL 2.0.7. Does nothing with a newer SDL. */
#ifndef PANDORY_SDL207_COMPAT_H
#define PANDORY_SDL207_COMPAT_H
#include <SDL2/SDL.h>
#if !SDL_VERSION_ATLEAST(2, 0, 9)
static inline int SDL_GameControllerRumble(SDL_GameController* p, Uint16 l, Uint16 h, Uint32 ms) { (void)p; (void)l; (void)h; (void)ms; return -1; }
#endif
#ifndef SDL_HINT_JOYSTICK_THREAD
#define SDL_HINT_JOYSTICK_THREAD "SDL_JOYSTICK_THREAD"
#endif
#if !SDL_VERSION_ATLEAST(2, 0, 14)
#define PANDORY_OLD_PAD_BUTTONS 1
#define SDL_SENSOR_GYRO 2
static inline SDL_bool SDL_GameControllerHasLED(SDL_GameController* p) { (void)p; return SDL_FALSE; }
static inline int SDL_JoystickSetLED(SDL_Joystick* j, Uint8 r, Uint8 g, Uint8 b) { (void)j; (void)r; (void)g; (void)b; return -1; }
static inline SDL_bool SDL_GameControllerHasSensor(SDL_GameController* p, int t) { (void)p; (void)t; return SDL_FALSE; }
static inline int SDL_GameControllerSetSensorEnabled(SDL_GameController* p, int t, SDL_bool on) { (void)p; (void)t; (void)on; return -1; }
static inline int SDL_GameControllerGetSensorData(SDL_GameController* p, int t, float* d, int n) { (void)p; (void)t; for (int i = 0; i < n; i++) d[i] = 0; return -1; }
static inline int SDL_OpenURL(const char* u) { (void)u; return -1; }
#endif
#if !SDL_VERSION_ATLEAST(2, 0, 18)
static inline int SDL_RenderSetVSync(SDL_Renderer* r, int v) { (void)r; (void)v; return -1; }
static inline SDL_bool SDL_GameControllerHasRumble(SDL_GameController* p) { (void)p; return SDL_FALSE; }
static inline const SDL_Rect* SDL_GetWindowMouseRect(SDL_Window* w) { (void)w; return NULL; }
static inline int SDL_SetWindowMouseRect(SDL_Window* w, const SDL_Rect* r) { (void)w; (void)r; return -1; }
#endif
#if !SDL_VERSION_ATLEAST(2, 0, 14)
#define SDL_WINDOW_METAL 0
#endif
#endif
