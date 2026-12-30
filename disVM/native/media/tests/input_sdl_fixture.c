/* Copyright (c) 2026 bhgv
 * EN: Source-authored SDL events and an independent DVI1 oracle.
 * RU: Исходные события SDL и независимый эталон DVI1.
 */
#include "input_sdl_fixture.h"
#include <stdio.h>
#include <string.h>

static const DvmSdlInputView view = {200,100,20,10,160,80}; /* 320x160 stage at 2x viewport scale. */


/* EN: Submit one copied mouse motion for specified window and device.
 * RU: Передать одно движение мыши окна/устройства. */
static int move(DvmSdlInput *source, Uint32 window, Uint32 which, int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEMOTION;
    event.motion.windowID = window;
    event.motion.which = which;
    event.motion.x = x;
    event.motion.y = y;
    return dvm_sdl_input_feed(source, &event, &view);
}


/* EN: Submit one physical key (scancode and symbol), repeat and modifier state.
 * RU: Передать физическую клавишу (scancode и symbol), repeat, модификаторы. */
static int key(DvmSdlInput *source, Uint32 window, Uint32 type, SDL_Scancode scan, SDL_Keycode code,
    int repeat, Uint16 mods)
{
    SDL_Event event = {0};
    event.type = type;
    event.key.windowID = window;
    event.key.repeat = (Uint8)repeat;
    event.key.keysym.scancode = scan;
    event.key.keysym.sym = code;
    event.key.keysym.mod = mods;
    return dvm_sdl_input_feed(source, &event, &view);
}


/* EN: Submit left mouse transition at stage (160,80), including synthetic cases.
 * RU: Передать основную кнопку в (160,80), включая синтетические случаи. */
static int button(DvmSdlInput *source, Uint32 window, Uint32 type, Uint32 which)
{
    SDL_Event event = {0};
    event.type = type;
    event.button.windowID = window;
    event.button.which = which;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = 100;
    event.button.y = 50;
    return dvm_sdl_input_feed(source, &event, &view);
}


/* EN: Full-width SDL contact identity, deliberately above a 32-bit cast.
 * RU: Полноразмерный идентификатор SDL-контакта, больше 32 бит. */
static int touch(DvmSdlInput *source, Uint32 window, Uint32 type, SDL_TouchID device,
    SDL_FingerID finger, float x)
{
    SDL_Event event = {0};
    event.type = type;
    event.tfinger.windowID = window;
    event.tfinger.touchId = device;
    event.tfinger.fingerId = finger;
    event.tfinger.x = x;
    event.tfinger.y = 0.5f;
    event.tfinger.pressure = 0.5f;
    return dvm_sdl_input_feed(source, &event, &view);
}


/* EN: Deliver focus transition for the explicitly selected window.
 * RU: Доставить изменение фокуса явно выбранного окна. */
static int focus(DvmSdlInput *source, Uint32 window, Uint8 transition)
{
    SDL_Event event = {0};
    event.type = SDL_WINDOWEVENT;
    event.window.windowID = window;
    event.window.event = transition;
    return dvm_sdl_input_feed(source, &event, &view);
}


#define EXPECT(call, expected) do { if ((call) != (expected)) { fprintf(stderr, "fixture line %d\n", __LINE__); return 0; } } while (0)


/* EN/RU: Contract in input_sdl_fixture.h. / Контракт в input_sdl_fixture.h. */
int test_sdl_input_feed(DvmSdlInput *source, Uint32 window)
{
    const SDL_TouchID device = 0x100000001LL;
    const SDL_FingerID finger = 0x200000001LL;
    EXPECT(move(source, window + 1U, 0, 100, 50), 0);
    EXPECT(move(source, window, SDL_TOUCH_MOUSEID, 100, 50), 0);
    EXPECT(move(source, window, 0, 10, 5), 1); /* signed letterbox (-20,-10) */
    EXPECT(key(source, window, SDL_KEYDOWN, SDL_SCANCODE_LSHIFT, SDLK_LSHIFT, 0, KMOD_LSHIFT), 1);
    EXPECT(key(source, window, SDL_KEYDOWN, SDL_SCANCODE_RSHIFT, SDLK_RSHIFT, 0, KMOD_SHIFT), 0);
    EXPECT(key(source, window, SDL_KEYDOWN, SDL_SCANCODE_A, SDLK_a, 0, KMOD_SHIFT), 1);
    EXPECT(key(source, window, SDL_KEYDOWN, SDL_SCANCODE_A, SDLK_a, 1, KMOD_SHIFT), 1);
    EXPECT(key(source, window, SDL_KEYUP, SDL_SCANCODE_LSHIFT, SDLK_LSHIFT, 0, KMOD_RSHIFT), 0);
    EXPECT(key(source, window, SDL_KEYUP, SDL_SCANCODE_A, SDLK_a, 0, KMOD_RSHIFT), 1);
    EXPECT(key(source, window, SDL_KEYUP, SDL_SCANCODE_RSHIFT, SDLK_RSHIFT, 0, 0), 1);
    SDL_Event event = {0};
    event.type = SDL_TEXTEDITING;
    event.edit.windowID = window;
    EXPECT(dvm_sdl_input_feed(source, &event, NULL), 0);
    event.type = SDL_TEXTINPUT;
    event.text.windowID = window;
    memcpy(event.text.text, "\xD0\x96\xF0\x9F\x99\x82", 7);
    EXPECT(dvm_sdl_input_feed(source, &event, NULL), 1);
    EXPECT(button(source, window, SDL_MOUSEBUTTONDOWN, 0), 1);
    EXPECT(touch(source, window, SDL_FINGERDOWN, device, finger, 0.5f), 1);
    EXPECT(button(source, window, SDL_MOUSEBUTTONUP, 0), 1);
    EXPECT(touch(source, window, SDL_FINGERUP, device, finger, 0.5f), 1);
    EXPECT(touch(source, window, SDL_FINGERDOWN, SDL_MOUSE_TOUCHID, finger, 0.5f), 0);
    EXPECT(touch(source, window, SDL_FINGERDOWN, device, finger, 0.5f), 1);
    EXPECT(button(source, window, SDL_MOUSEBUTTONDOWN, 0), 0);
    EXPECT(touch(source, window, SDL_FINGERMOTION, device, finger, 0.75f), 1);
    EXPECT(touch(source, window, SDL_FINGERUP, device, finger, 0.75f), 1);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEWHEEL;
    event.wheel.windowID = window;
    event.wheel.mouseX = 100;
    event.wheel.mouseY = 50;
    event.wheel.preciseY = 1.5f;
    event.wheel.direction = SDL_MOUSEWHEEL_FLIPPED;
    EXPECT(dvm_sdl_input_feed(source, &event, &view), 1);
    EXPECT(focus(source, window + 1U, SDL_WINDOWEVENT_FOCUS_LOST), 0);
    EXPECT(focus(source, window, SDL_WINDOWEVENT_FOCUS_LOST), 1);
    EXPECT(key(source, window, SDL_KEYDOWN, SDL_SCANCODE_C, SDLK_c, 0, 0), 0);
    EXPECT(focus(source, window, SDL_WINDOWEVENT_FOCUS_GAINED), 0);
    EXPECT(key(source, window, SDL_KEYUP, SDL_SCANCODE_C, SDLK_c, 0, 0), 0);
    EXPECT(key(source, window, SDL_KEYDOWN, SDL_SCANCODE_B, SDLK_b, 0, 0), 1);
    return 1;
}


/* EN/RU: Contract in input_sdl_fixture.h. / Контракт в input_sdl_fixture.h. */
void test_sdl_input_expected(unsigned index, StyxRpcInputEvent *e)
{
    static const unsigned kind[] = {2,1,1,1,1,1,4,2,6,2,6,6,6,6,3,5,1};
    static const unsigned phase[] = {1,1,1,1,0,0,0,2,1,3,3,1,2,3,0,0,1};
    static const unsigned code[] = {1,16,65,65,65,16,0,1,1,1,1,1,1,1,0,0,66};
    memset(e, 0, sizeof(*e));
    e->kind = kind[index];
    e->phase = phase[index];
    e->code = code[index];
    if (index < 6)
    {
        e->x = -20*256;
        e->y = -10*256;
        e->value = index >= 2 && index <= 4 ? 'A' : 0;
    }
    else if (index == 6)
    {
        e->length = 6;
        memcpy(e->text, "\xD0\x96\xF0\x9F\x99\x82", 6);
    }
    else if (index < 15)
    {
        e->x = (index == 12 || index == 13 ? 260 : 160)*256;
        e->y = 80*256;
        if (e->kind == STYXRPC_INPUT_TOUCH)
        {
            e->value = 32768;
            e->flags = index >= 11 ? 1U : 0U;
        }
        else if (index == 14)
        {
            e->value = -384;
        }
    }
    else if (index == 16)
    {
        e->value = 'b';
    }
}
