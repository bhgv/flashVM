/* Copyright (c) 2026 bhgv
 * EN: Decode one original stereo frame independently of the VM and device.
 * RU: Декодировать оригинальный стереокадр независимо от VM и устройства.
 */
#include "flashvm/sound_sample_data.h"
#include <stdio.h>


/* EN: Query geometry then convert two big-endian float32 values to S16.
 * RU: Запросить геометрию, затем преобразовать два big-endian float32 в S16. */
int main(void)
{
    const unsigned char data[8] = {0x3e, 0x80, 0, 0, 0xbe, 0x80, 0, 0};
    short pcm[2];
    size_t frames = 0;
    int more = 0;
    if (fvm_sound_sample_data_pcm(data, sizeof(data), 0, 0, 0, &frames, &more) != FVM_OK ||
        frames != 1 || more ||
        fvm_sound_sample_data_pcm(data, sizeof(data), 0, pcm, 2, &frames, &more) != FVM_OK ||
        pcm[0] != 8192 || pcm[1] != -8192 || frames != 1 || more)
    {
        fprintf(stderr, "PCM block conversion failed\n");
        return 1;
    }
    printf("frames=%lu left=%d right=%d more=%d\n", (unsigned long)frames, pcm[0], pcm[1], more);
    return 0;
}
