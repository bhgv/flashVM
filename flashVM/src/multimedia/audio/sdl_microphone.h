/* Copyright (c) 2026 bhgv
 * EN: Connect explicitly selected SDL2 capture to the Linux desktop FlashVM owner.
 * RU: Подключать выбранный захват SDL2 к владельцу FlashVM в настольном Linux.
 */
#ifndef FVM_SDL_MICROPHONE_H
#define FVM_SDL_MICROPHONE_H /* Private desktop host capture boundary. */
#include "../../standard/microphone_echo.h"

#define FVM_SDL_MICROPHONE_WAIT_MS 10     /* Bound the owner poll interval while capture is granted. */
#define FVM_SDL_MICROPHONE_SWF_MIN 6U     /* Earliest SWF profile with the Microphone class. */

typedef struct FVM_SdlMicrophone FVM_SdlMicrophone; /* Own a granted SDL device and its sample ring. */


/* EN: List SDL input device labels without opening a device.
 * RU: Напечатать имена источников SDL без открытия устройства. */
FVM_Result fvm_sdl_microphone_list(void);


/* [GC:] EN: Register the borrowed device label on the owner and allocate a paused source.
 * The host must release out on success. A capture device opens only while requested by the VM.
 * RU: Зарегистрировать заимствованное имя и выделить остановленный источник у владельца.
 * При успехе хост освобождает out. Устройство открывается по запросу VM. */
FVM_Result fvm_sdl_microphone_open(FVM_Context *context, const char *device, FVM_SdlMicrophone **out);


/* [GC:] EN: Read demand, reconfigure capture if needed and deliver one bounded block on the owner.
 * The optional playback query borrows userdata while echo suppression is enabled.
 * NULL capture is a no-op. NOT_FOUND indicates a device failure and ends this capture grant.
 * RU: Проверить запрос, настроить захват и передать один ограниченный блок у владельца.
 * При включённом подавлении эха необязательный запрос звука получает заимствованный userdata.
 * NULL ничего не делает. NOT_FOUND завершает разрешение при отказе устройства. */
FVM_Result fvm_sdl_microphone_poll(FVM_SdlMicrophone *capture, FVM_Context *context,
    FVM_MicrophoneReferenceQuery playback, void *userdata);


/* EN: Stop native capture and discard buffered samples; a later poll may reopen it.
 * RU: Остановить захват и отбросить очередь. Следующий опрос может открыть устройство снова. */
void fvm_sdl_microphone_suspend(FVM_SdlMicrophone *capture);


/* EN: Stop and join capture before freeing the host state; close accepts NULL.
 * RU: Остановить захват до освобождения хоста. Допускается NULL. */
void fvm_sdl_microphone_close(FVM_SdlMicrophone *capture);
#endif
