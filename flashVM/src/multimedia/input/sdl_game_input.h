/* Copyright (c) 2026 bhgv
 * EN: Optional owner-thread SDL2 joystick provider for a standalone player.
 * RU: Необязательный SDL2-провайдер джойстиков в потоке владельца плеера.
 */
#ifndef FVM_SDL_GAME_INPUT_H
#define FVM_SDL_GAME_INPUT_H /* Private host declaration guard / Защита объявлений. */
#include "flashvm/game_input.h"

#define FVM_SDL_GAME_INPUT_WAIT_MS 10U /* Maximum idle poll delay in ms / Предел ожидания опроса, мс. */

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct FVM_SdlGameInput FVM_SdlGameInput; /* Owned provider / Владелец провайдера. */


/* EN: Acquire one SDL joystick subsystem reference, exclusively register the
 * supplied live context and discover initial devices. Return a new owned
 * provider through out only on success. UNSUPPORTED means SDL could not
 * initialize; the context remains unsupported. Owner thread; no guest calls.
 * RU: Взять одну ссылку подсистемы SDL, монопольно зарегистрировать живой
 * контекст и обнаружить устройства. В out — владелец только при успехе.
 * UNSUPPORTED — SDL не запустилась, контекст остаётся без поддержки.
 * Поток владельца; без вызова гостя. */
FVM_Result fvm_sdl_game_input_open(FVM_Context *context, FVM_SdlGameInput **out);


/* EN: Reconcile connected joysticks and offer complete enabled samples at the
 * caller's monotonic milliseconds. No SDL event consumption or guest calls.
 * A null provider is a no-op. Use the same owner thread/context until close.
 * RU: Сверить подключения и предложить полные разрешённые выборки по
 * монотонным миллисекундам владельца. Не извлекает события SDL, не вызывает
 * гостя. NULL — ничего не делать; тот же поток и контекст до close. */
FVM_Result fvm_sdl_game_input_poll(FVM_SdlGameInput *provider, double milliseconds);


/* EN: Return the current recommended maximum owner wait, shortened by enabled
 * positive intervals; NULL returns the default maximum. It is not a guarantee
 * of real-time sampling. RU: Рекомендованный предел ожидания с учётом
 * положительных интервалов; NULL даёт обычный предел. Не гарантия real-time. */
unsigned int fvm_sdl_game_input_wait_ms(const FVM_SdlGameInput *provider);


/* EN: Retire every registered token, clear context support, close SDL handles
 * and release our subsystem reference. NULL allowed; call before destroying
 * the context, on its owner thread. RU: Снять маркеры, отменить поддержку,
 * закрыть SDL и отпустить свою ссылку. NULL допустим; до удаления контекста,
 * в его потоке владельца. */
void fvm_sdl_game_input_close(FVM_SdlGameInput *provider);

#ifdef __cplusplus
}
#endif
#endif
