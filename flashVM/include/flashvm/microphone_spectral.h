/* Copyright (c) 2026 bhgv
 * EN: Optional host-controlled frequency-band voice isolation.
 * RU: Необязательное разделение частотных полос голоса по запросу хоста.
 */
#ifndef FLASHVM_MICROPHONE_SPECTRAL_H
#define FLASHVM_MICROPHONE_SPECTRAL_H
#include "avm1_microphone.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_MICROPHONE_SPECTRAL_OFF 0U       /* Default, unmodified capture / Без фильтра. */
#define FVM_MICROPHONE_SPECTRAL_5_TO_3 1U    /* Fifth band to third / Пятая полоса в третью. */
#define FVM_MICROPHONE_SPECTRAL_BINS_PER_BAND 3U /* One band width in bins / Ширина полосы. */
#define FVM_MICROPHONE_SPECTRAL_GROUP_BANDS 5U /* Repeating group of five / Группа пяти. */
#define FVM_MICROPHONE_SPECTRAL_INPUT_BAND 4U  /* Zero-based fifth band / Пятая с нуля. */
#define FVM_MICROPHONE_SPECTRAL_OUTPUT_BAND 2U /* Zero-based third band / Третья с нуля. */
#define FVM_MICROPHONE_SPECTRAL_MAX_FFT 2048U /* Largest supported FFT/window / Макс. окно. */


/* EN: Select the optional spectral voice mode for the currently granted mic.
 * Owner thread between script/GC calls; OFF is default. No hardware/device
 * change. Invalid mode or allocation failure leaves old mode unchanged.
 * RU: Выбрать режим спектрального разделения для выданного микрофона.
 * Поток владельца вне сценария/GC; по умолчанию OFF. Без изменения устройства.
 * Ошибка режима или выделения сохраняет прежний режим. */
FVM_API FVM_Result fvm_avm1_microphone_set_spectral_mode(FVM_Context *context, unsigned int mode);


/* EN: Copy current mode and nominal algorithmic latency (capture samples).
 * Both outputs are required, unchanged on error. NOT_FOUND without grant.
 * Filter latency is one FFT window (about 46 ms); OFF has zero latency.
 * RU: Прочитать режим и номинальную задержку в отсчётах захвата.
 * Оба выходных указателя обязательны, при ошибке неизменны. Нет разрешения —
 * NOT_FOUND. Задержка фильтра — одно FFT-окно (около 46 мс); OFF — ноль. */
FVM_API FVM_Result fvm_avm1_microphone_get_spectral_mode(FVM_Context *context,
    unsigned int *mode, unsigned int *latency_samples);

#ifdef __cplusplus
}
#endif
#endif
