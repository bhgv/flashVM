/* Copyright (c) 2026 bhgv
 * EN: Linux key/button to Flash virtual-key and US polling mapping.
 * RU: Сопоставление клавиш Linux с виртуальными клавишами Flash и US ASCII.
 */
#include "input_evdev_internal.h"

static const unsigned char keys[KEY_MAX + 1U] = { /* Flash virtual key slots, not ASCII layout. */
    [KEY_A] = 65, [KEY_B] = 66, [KEY_C] = 67, [KEY_D] = 68, [KEY_E] = 69,
    [KEY_F] = 70, [KEY_G] = 71, [KEY_H] = 72, [KEY_I] = 73, [KEY_J] = 74,
    [KEY_K] = 75, [KEY_L] = 76, [KEY_M] = 77, [KEY_N] = 78, [KEY_O] = 79,
    [KEY_P] = 80, [KEY_Q] = 81, [KEY_R] = 82, [KEY_S] = 83, [KEY_T] = 84,
    [KEY_U] = 85, [KEY_V] = 86, [KEY_W] = 87, [KEY_X] = 88, [KEY_Y] = 89,
    [KEY_Z] = 90, [KEY_0] = 48, [KEY_1] = 49, [KEY_2] = 50, [KEY_3] = 51,
    [KEY_4] = 52, [KEY_5] = 53, [KEY_6] = 54, [KEY_7] = 55, [KEY_8] = 56, [KEY_9] = 57,
    [KEY_KP0] = 96, [KEY_KP1] = 97, [KEY_KP2] = 98, [KEY_KP3] = 99, [KEY_KP4] = 100,
    [KEY_KP5] = 101, [KEY_KP6] = 102, [KEY_KP7] = 103, [KEY_KP8] = 104, [KEY_KP9] = 105,
    [KEY_F1] = 112, [KEY_F2] = 113, [KEY_F3] = 114, [KEY_F4] = 115, [KEY_F5] = 116,
    [KEY_F6] = 117, [KEY_F7] = 118, [KEY_F8] = 119, [KEY_F9] = 120, [KEY_F10] = 121,
    [KEY_F11] = 122, [KEY_F12] = 123,
    [KEY_BACKSPACE] = 8, [KEY_TAB] = 9, [KEY_ENTER] = 13, [KEY_KPENTER] = 13,
    [KEY_LEFTSHIFT] = 16, [KEY_RIGHTSHIFT] = 16, [KEY_LEFTCTRL] = 17, [KEY_RIGHTCTRL] = 17,
    [KEY_LEFTALT] = 18, [KEY_RIGHTALT] = 18, [KEY_CAPSLOCK] = 20, [KEY_NUMLOCK] = 144,
    [KEY_ESC] = 27, [KEY_SPACE] = 32, [KEY_PAGEUP] = 33, [KEY_PAGEDOWN] = 34,
    [KEY_END] = 35, [KEY_HOME] = 36, [KEY_LEFT] = 37, [KEY_UP] = 38,
    [KEY_RIGHT] = 39, [KEY_DOWN] = 40, [KEY_INSERT] = 45, [KEY_DELETE] = 46,
    [KEY_SEMICOLON] = 186, [KEY_EQUAL] = 187, [KEY_COMMA] = 188, [KEY_MINUS] = 189,
    [KEY_DOT] = 190, [KEY_SLASH] = 191, [KEY_GRAVE] = 192, [KEY_LEFTBRACE] = 219,
    [KEY_BACKSLASH] = 220, [KEY_RIGHTBRACE] = 221, [KEY_APOSTROPHE] = 222,
    [BTN_LEFT] = STYXRPC_INPUT_PRIMARY, [BTN_MIDDLE] = STYXRPC_INPUT_MIDDLE,
    [BTN_RIGHT] = STYXRPC_INPUT_SECONDARY
};


/* EN/RU: Contract in input_evdev_internal.h. / Контракт в input_evdev_internal.h. */
unsigned dvm_evdev_key(unsigned code)
{
    return code <= KEY_MAX ? keys[code] : 0;
}


/* EN/RU: Contract in input_evdev_internal.h. / Контракт в input_evdev_internal.h. */
unsigned dvm_evdev_ascii(const DvmEvdevMapper *mapper, unsigned code)
{
    int shift = mapper->counts[16] != 0;
    int capital = (mapper->flags & STYXRPC_INPUT_CAPS) != 0;
    if (mapper->counts[17] || mapper->counts[18])
    {
        return 0;
    }
    if (code >= 65 && code <= 90)
    {
        return shift != capital ? code : code + 32U;
    }
    if (code >= 48 && code <= 57)
    {
        return shift ? (unsigned)")!@#$%^&*("[code - 48U] : code;
    }
    if (code >= 96 && code <= 105 && (mapper->flags & STYXRPC_INPUT_NUM))
    {
        return code - 48U;
    }
    if (code >= 186 && code <= 192)
    {
        return (unsigned)(shift ? ":+<_>?~" : ";=,-./`")[code - 186U];
    }
    if (code >= 219 && code <= 222)
    {
        return (unsigned)(shift ? "{|}\"" : "[\\]'")[code - 219U];
    }
    return code == 8 || code == 9 || code == 13 || code == 27 || code == 32 ? code : 0;
}
