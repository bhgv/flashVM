/* Copyright (c) 2026 bhgv
 * EN: Feed one explicitly authorized host microphone to AVM1 publication.
 * RU: Предоставить публикации AVM1 один явно разрешённый хостом микрофон.
 */
#ifndef FLASHVM_AVM1_MICROPHONE_H
#define FLASHVM_AVM1_MICROPHONE_H /* Public C89 capture boundary. */
#include "multimedia.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_AVM1_MICROPHONE_NAME_MAX_BYTES 1024U /* Limit the copied UTF-8 device label. */
#define FVM_AVM1_MICROPHONE_MAX_SAMPLES 4096U    /* Maximum mono sample frames per owner call. */
#define FVM_AVM1_MICROPHONE_LOW_HZ 5512U        /* FLV's nominal 5 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_DEFAULT_HZ 11025U   /* FLV's nominal 11 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_MEDIUM_HZ 22050U    /* FLV's nominal 22 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_HIGH_HZ 44100U      /* FLV's nominal 44 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ 4000U /* Actual playback mono reference / Опорный моносигнал. */
#define FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES 1024U   /* Up to 256 ms, oldest first / До 256 мс. */


/* [GC:] EN: Copy a UTF-8 microphone label into the context, or revoke it with NULL.
 * Call between script invocations on the owner thread. The host owns the device.
 * RU: Скопировать имя микрофона UTF-8 в контекст или отозвать его с NULL.
 * Вызывать между запусками сценария в потоке-владельце. Устройство принадлежит хосту. */
FVM_API FVM_Result fvm_avm1_set_microphone_source(FVM_Context *context, const char *name);


/* [GC:] EN: Replace the host microphone source on the idle owner of context. Copy
 * nonempty UTF-8 name and the exact trusted HTTP(S) URL of retained AVM2 root
 * movie after initialization. Limit enumeration and acquisition to that URL.
 * Bad arguments return INVALID_ARGUMENT, absent source NOT_FOUND, unsupported
 * URL UNSUPPORTED, allocation failure OUT_OF_MEMORY. Replacement can notify the
 * old device after commit. Revoke with fvm_avm1_set_microphone_source(context, 0).
 * RU: Между вызовами скрипта у владельца context заменить источник микрофона.
 * Копируются непустое имя name в UTF-8 и точный доверенный URL HTTP(S)
 * удерживаемого инициализированного корня AVM2 movie. Перечисление и выдача
 * доступны по этому URL. Ошибки аргументов дают INVALID_ARGUMENT, отсутствие
 * адреса — NOT_FOUND, неподдерживаемый URL — UNSUPPORTED, нехватка памяти —
 * OUT_OF_MEMORY. После замены возможно уведомление прежнего устройства.
 * Для отзыва вызвать fvm_avm1_set_microphone_source(context, 0). */
FVM_API FVM_Result fvm_avm2_set_microphone_source_for_movie(FVM_Context *context,
    FVM_Object *movie, const char *name);


/* EN: Report the requested mono sample rate in Hz on the owner thread.
 * Zero means neither a publication nor local monitoring needs capture.
 * RU: Вернуть запрошенную частоту моно в Гц в потоке-владельце.
 * Ноль означает, что захват не нужен ни для публикации, ни для локального прослушивания. */
FVM_API FVM_Result fvm_avm1_microphone_rate(FVM_Context *context, unsigned int *rate);


/* [GC:] EN: Borrow one native-endian mono PCM S16 block at the requested rate.
 * Use frame.seconds for the first sample in the host monotonic time base.
 * Without a timestamp, estimate it from receipt time and sample count.
 * NULL marks capture muted. Call on the owner outside script execution.
 * Status/activity callbacks can run synchronously. No bytes are retained on return.
 * RU: Заимствовать блок моно PCM S16 в порядке байтов машины с заданной частотой.
 * В frame.seconds передать время первого отсчёта по монотонным часам хоста.
 * Без метки время оценивается по моменту получения и числу отсчётов.
 * NULL отмечает остановку захвата. Вызывать у владельца вне сценария.
 * События состояния и активности могут вызываться синхронно. Буфер не сохраняется. */
FVM_API FVM_Result fvm_avm1_microphone_frame(FVM_Context *context, const FVM_MediaFrame *frame);


/* EN: Read the current registered source's script echo-suppression request.
 * This is a preference, not AEC availability. No source -> NOT_FOUND.
 * Invalid phase/out or no source leaves out unchanged; owner thread only.
 * RU: Прочитать запрос подавления эха скриптом для зарегистрированного источника.
 * Это предпочтение, а не доступность AEC. Нет источника -> NOT_FOUND.
 * Неверная фаза/out или нет источника — out неизменен; только владелец. */
FVM_API FVM_Result fvm_avm1_microphone_echo_requested(FVM_Context *context, int *out);


/* [GC:] EN: Deliver captured mono PCM as above with an optional borrowed,
 * already-played 4 kHz mono native-endian S16 reference, oldest first.
 * Count 0 means no reference; positive count needs a nonnull buffer and frame.
 * Oversized or inconsistent reference is rejected before capture mutation.
 * Neither input is retained. Uses the existing bounded software suppressor
 * only when requested and not replaced by a confirmed enhanced adapter. Not full-duplex adaptive AEC and no device access.
 * RU: Передать захват моно PCM как выше с необязательным заимствованным уже
 * проигранным моно S16 4 кГц, сначала старые отсчёты, порядок байтов машины.
 * Count 0 — нет опоры; положительное число требует буфер и frame.
 * Неверная опора отклоняется до изменений захвата. Буферы не сохраняются.
 * Ограниченное программное подавление по запросу, если его не заменил
 * подтверждённый enhanced-адаптер.
 * Это не полнодуплексный адаптивный AEC; без доступа к устройству. */
FVM_API FVM_Result fvm_avm1_microphone_frame_with_reference(FVM_Context *context,
    const FVM_MediaFrame *frame, const short *reference, size_t count);

/* EN: Enhanced capture is supplied by a real owner adapter, not inferred
 * from the legacy correlated-playback suppressor.
 * RU: Enhanced capture предоставляется реальным адаптером владельца,
 * а не выводится из наличия старого подавителя коррелированного звука. */
typedef enum FVM_MicrophoneEnhancedMode
{
    FVM_MIC_ENHANCED_OFF = 0,
    FVM_MIC_ENHANCED_FULL_DUPLEX = 1,
    FVM_MIC_ENHANCED_HALF_DUPLEX = 2,
    FVM_MIC_ENHANCED_HEADSET = 3,
    FVM_MIC_ENHANCED_SPEAKER_MUTE = 4
} FVM_MicrophoneEnhancedMode;

#define FVM_MIC_ENHANCED_MODE_OFF (1U << FVM_MIC_ENHANCED_OFF)
#define FVM_MIC_ENHANCED_MODE_FULL_DUPLEX (1U << FVM_MIC_ENHANCED_FULL_DUPLEX)
#define FVM_MIC_ENHANCED_MODE_HALF_DUPLEX (1U << FVM_MIC_ENHANCED_HALF_DUPLEX)
#define FVM_MIC_ENHANCED_MODE_HEADSET (1U << FVM_MIC_ENHANCED_HEADSET)
#define FVM_MIC_ENHANCED_MODE_SPEAKER_MUTE (1U << FVM_MIC_ENHANCED_SPEAKER_MUTE)
#define FVM_MIC_ENHANCED_MODE_ALL (FVM_MIC_ENHANCED_MODE_OFF | FVM_MIC_ENHANCED_MODE_FULL_DUPLEX | \
    FVM_MIC_ENHANCED_MODE_HALF_DUPLEX | FVM_MIC_ENHANCED_MODE_HEADSET | FVM_MIC_ENHANCED_MODE_SPEAKER_MUTE)


/* EN: Copied options, no pointers to device or VM state.
 * RU: Копируемые параметры, без указателей на устройство и VM. */
typedef struct FVM_MicrophoneEnhancedOptions
{
    unsigned long struct_size; /* Must be sizeof(*options). / Размер. */
    FVM_MicrophoneEnhancedMode mode; /* Applied/requested processing mode. / Режим. */
    int echo_path_ms; /* 128 or 256 ms. / Длина эхотракта. */
    int non_linear_processing; /* 0 or 1. / Нелинейное подавление. */
    int is_voice_detected; /* -1 disabled/unknown, 0 absent, 1 present. / VAD. */
} FVM_MicrophoneEnhancedOptions;


/* EN: Initialize portable option defaults, independent of a device.
 * RU: Инициализировать переносимые значения по умолчанию, без устройства. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_init(FVM_MicrophoneEnhancedOptions *out);


/* EN: Declare already initialized enhanced processing for the active host
 * microphone. The owner provides the supported mode mask and actual applied
 * options; zero modes plus null effective revokes the adapter. At least one
 * non-OFF mode must be supported. Does not open devices or process audio.
 * Call outside script on the owner; existing microphone permissions are unchanged.
 * RU: Объявить уже инициализированную обработку активного микрофона хоста.
 * Владелец передаёт маску режимов и реально применённые параметры; нулевая
 * маска и null отзывают адаптер. Нужен хотя бы один режим кроме OFF.
 * Без открытия устройств и обработки звука. Владелец вне скрипта. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_adapter(FVM_Context *context,
    unsigned int supported_modes, const FVM_MicrophoneEnhancedOptions *effective);


/* EN: Read confirmed options for the live current microphone. On NOT_FOUND
 * there is no enhanced adapter. Both VM engines may call this owner function;
 * output is size checked and unchanged on failure.
 * RU: Прочитать подтверждённые параметры живого текущего микрофона.
 * NOT_FOUND — адаптер отсутствует. Общая функция обоих движков; при
 * ошибке out не меняется, проверяется размер. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_read(FVM_Context *context,
    FVM_Object *microphone, FVM_MicrophoneEnhancedOptions *out);


/* EN: Request a whole validated option set, coalescing pending changes. No
 * device call, script callback or claim of successful processing. A request
 * can be called from interpreter or JIT, read remains the applied state.
 * RU: Запросить целый проверенный набор, объединяя изменения. Без вызова
 * устройства, callback и утверждения об успешной обработке. Доступно
 * интерпретатору и JIT; read возвращает применённое состояние. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_request(FVM_Context *context,
    FVM_Object *microphone, const FVM_MicrophoneEnhancedOptions *requested);


/* EN: Take the latest pending request once in the owner safe point. The
 * nonzero ticket is never reused in the context, including device replacement.
 * No pending request -> NOT_FOUND, outputs unchanged.
 * RU: Однократно взять последний запрос в безопасной точке владельца.
 * Ненулевой ticket не повторяется в контексте, даже при замене устройства.
 * Нет запроса -> NOT_FOUND; выходы не изменяются. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_take(FVM_Context *context,
    unsigned long *ticket, FVM_MicrophoneEnhancedOptions *requested);


/* EN: Complete a taken request at the owner safe point. Null effective
 * rejects it, retaining previous applied options. Stale or untaken ticket
 * -> NOT_FOUND. A non-null effective must describe actual adapter output.
 * RU: Завершить взятый запрос в безопасной точке владельца. Null effective
 * отклоняет, сохраняя прежние параметры. Устаревший/невзятый ticket ->
 * NOT_FOUND. Ненулевой effective описывает реальные параметры адаптера. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_complete(FVM_Context *context,
    unsigned long ticket, const FVM_MicrophoneEnhancedOptions *effective);

/* EN: Report current adapter VAD without replacing the adapter or pending
 * request. Call outside script; -1 means disabled/unavailable.
 * RU: Сообщить текущее VAD адаптера без его замены и отмены запроса.
 * Вызывать вне скрипта; -1 — отключено/недоступно. */
FVM_API FVM_Result fvm_avm1_microphone_enhanced_report_voice(FVM_Context *context, int detected);

#ifdef __cplusplus
}
#endif
#endif
