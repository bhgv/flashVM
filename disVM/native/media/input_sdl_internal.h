/* Copyright (c) 2026 bhgv
 * EN: Bounded SDL2 input state, protected by one source mutex.
 * RU: Ограниченное состояние SDL2-ввода под одним mutex источника.
 */
#ifndef DVM_MEDIA_INPUT_SDL_INTERNAL_H
#define DVM_MEDIA_INPUT_SDL_INTERNAL_H
#include "input_sdl.h"

#define DVM_SDL_INPUT_WAIT_MS 10U /* Idle cancellation observation period. */

extern const DvmInputDriver dvm_input_sdl; /* Internal driver table, tested directly. */


/* EN: Stable native touch identity until balanced END, slot ID on the wire.
 * RU: Стабильная нативная пара до END, ID слота на проводе. */
typedef struct DvmSdlContact
{
    SDL_TouchID device;  /* Full native signed ID, never truncated. */
    SDL_FingerID finger; /* Full native signed ID. */
    int active;          /* Contact admitted by this generation. */
    int primary;         /* Stable primary flag, never promotes later contact. */
} DvmSdlContact;


struct DvmSdlInput
{
    SDL_mutex *mutex; /* Own circular queue and mapper lock. */
    SDL_cond *ready;  /* Notify waiting deferred reader. */
    Uint32 window;   /* Explicit window ID, no pointer ownership. */
    unsigned width;  /* Fixed stage width in pixels. */
    unsigned height; /* Fixed stage height in pixels. */
    unsigned contacts; /* Declared bound. */
    int focused;     /* Host focus retained across opens. */
    int active;      /* One admitted reader. */
    int failed;      /* Sticky failure for current open. */
    int retired;     /* Permanent source withdrawal. */
    unsigned head;   /* Read position in ring. */
    unsigned count;  /* Number of queued complete records. */
    StyxRpcInputEvent ring[DVM_SDL_INPUT_QUEUE]; /* Source-owned, copied values. */
    unsigned char key[SDL_NUM_SCANCODES]; /* Per-native key virtual slot. */
    unsigned short holds[256]; /* Combined virtual key holds. */
    unsigned char buttons[4]; /* Observed mouse buttons, indexed by DVI1 code. */
    DvmSdlContact touch[STYXRPC_INPUT_MAX_CONTACTS]; /* Active contacts. */
    double wheel_fraction; /* Signed sub-Q24.8 wheel remainder. */
    int32_t x; /* Last pointer X, signed Q24.8. */
    int32_t y; /* Last pointer Y, signed Q24.8. */
};


/* EN: Clear only transition mapper, not queued records/focus.
 * RU: Сбросить только преобразователь переходов, не очередь/фокус. */
void dvm_sdl_input_clear(DvmSdlInput *source);


/* EN: Translate one authorized focused event under source lock. Returns
 * 1 plus complete out, 0 unsupported/orphan, -1 invalid/overflow. No SDL I/O.
 * RU: Преобразовать допущенное событие под mutex. 1 + запись out, 0
 * неподдержанное/сиротское, -1 ошибка/переполнение. Без SDL I/O. */
int dvm_sdl_input_map(DvmSdlInput *source, const SDL_Event *event, const DvmSdlInputTransform *view,
    StyxRpcInputEvent *out);


/* EN: Map an SDL key with per-scancode ownership, existing Flash key rules.
 * RU: Преобразовать клавишу SDL с владением scancode по правилам Flash. */
int dvm_sdl_input_key(DvmSdlInput *source, const SDL_KeyboardEvent *key, StyxRpcInputEvent *out);

#endif
