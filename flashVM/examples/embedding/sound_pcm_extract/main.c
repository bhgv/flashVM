/* Copyright (c) 2026 bhgv
 * EN: Convert two original mono PCM values to stereo IEEE floats without starting a VM.
 * RU: Преобразовать два собственных отсчёта PCM mono в стерео IEEE float без запуска VM.
 */
#include "flashvm/sound_pcm_extract.h" /* EN/RU: Common C89 converter / Общий конвертер C89. */
#include <stdio.h> /* EN/RU: Demonstrate bytes and failures / Показать байты и ошибки. */


/* EN: Query the exact output length, then convert and display the first pair.
 * RU: Запросить точную длину, преобразовать и показать байты первой пары. */
int main(void)
{
    const short pcm[] = {-32768, 16384}; /* EN/RU: Two analytical mono values / Два аналитических отсчёта. */
    unsigned char bytes[4 * FVM_SOUND_EXTRACT_FRAME_BYTES]; /* EN/RU: Caller-owned output / Буфер вызывающего. */
    size_t frames = 0; /* EN/RU: Output stereo-pair count / Число выходных стереопар. */
    FVM_Result result = fvm_sound_pcm_extract(pcm, 2, 22050, 1, 0, 100, 0, 0, 0, &frames); /* EN/RU: Query only / Только запрос. */
    if (result != FVM_OK || frames != 4) /* EN/RU: Check four output frames, not 100 / Проверить четыре кадра. */
    {
        fprintf(stderr, "PCM query failed: %d\n", result); /* EN/RU: Report actual error / Сообщить ошибку. */
        return 1; /* EN/RU: No output is ready / Выход не готов. */
    }
    result = fvm_sound_pcm_extract(pcm, 2, 22050, 1, 0, frames, 0, bytes, sizeof(bytes), &frames); /* EN/RU: Convert / Преобразовать. */
    if (result != FVM_OK) /* EN/RU: Never display unavailable data / Не показывать недоступные данные. */
    {
        fprintf(stderr, "PCM convert failed: %d\n", result); /* EN/RU: Report conversion error / Сообщить ошибку. */
        return 1; /* EN/RU: Nothing to release / Освобождать нечего. */
    }
    printf("pairs=%lu first=%02x%02x%02x%02x\n", (unsigned long)frames, /* EN/RU: Show exact wire sample / Показать байты. */
        (unsigned int)bytes[0], (unsigned int)bytes[1], (unsigned int)bytes[2], (unsigned int)bytes[3]); /* EN/RU: -1.0 / Минус единица. */
    return frames == 4 && bytes[0] == 0xbf && bytes[1] == 0x80 && !bytes[2] && !bytes[3] ? 0 : 1; /* EN/RU: Check and exit / Сверить и выйти. */
} /* EN/RU: Locally owned arrays expire / Локальные массивы уничтожены. */
