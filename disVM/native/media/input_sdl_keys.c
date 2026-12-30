/* Copyright (c) 2026 bhgv
 * EN: SDL key transitions with independent native holds and shared Flash mapping.
 * RU: Переходы SDL с отдельным учётом удержаний и общим кодом Flash.
 */
#include "input_sdl_internal.h"
#include "keyboard_sdl.h"


/* EN/RU: Contract in input_sdl_internal.h. / Контракт в input_sdl_internal.h. */
int dvm_sdl_input_key(DvmSdlInput *source, const SDL_KeyboardEvent *key, StyxRpcInputEvent *out)
{
    unsigned native = (unsigned)key->keysym.scancode;
    if (!native || native >= SDL_NUM_SCANCODES)
    {
        return 0;
    }
    unsigned code = source->key[native];
    int pressed = key->type == SDL_KEYDOWN;
    if (pressed)
    {
        if (key->repeat)
        {
            if (!code)
            {
                return 0;
            }
        }
        else
        {
            if (code)
            {
                return 0;
            }
            code = fvm_desktop_key_code(key->keysym.sym);
            if (!code || code > 255U)
            {
                return 0;
            }
            source->key[native] = (unsigned char)code;
            if (source->holds[code]++ != 0)
            {
                return 0;
            }
        }
    }
    else
    {
        if (!code)
        {
            return 0;
        }
        source->key[native] = 0;
        if (--source->holds[code] != 0)
        {
            return 0;
        }
    }
    SDL_Keymod mods = (SDL_Keymod)key->keysym.mod;
    out->kind = STYXRPC_INPUT_KEY;
    out->phase = (unsigned)pressed;
    out->code = code;
    out->x = source->x;
    out->y = source->y;
    out->flags = ((mods & KMOD_CAPS) ? STYXRPC_INPUT_CAPS : 0U) |
        ((mods & KMOD_NUM) ? STYXRPC_INPUT_NUM : 0U);
    out->value = (mods & (KMOD_CTRL | KMOD_ALT)) ? 0 : (int32_t)fvm_desktop_key_ascii(key->keysym.sym, mods);
    return 1;
}
