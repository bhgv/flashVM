/* Copyright (c) 2026 bhgv
 * EN: Exercise bounded two-tile ScreenVideo2 key classification without any SDK.
 * RU: Проверить классификацию двух блоков ScreenVideo2 без SDK и выходов за границы.
 */
#include "../src/multimedia/video/swf_screen2.h"
#include <stdio.h>
#include <string.h>


/* EN: Return nonzero if any classification differs from the intended key status.
 * Only packet metadata is tested here; the full decoder has a separate regression.
 * RU: Вернуть ненулевой результат при ошибке классификации.
 * Здесь только метаданные; полное декодирование проверяется отдельным тестом.
 */
int main(void)
{
    /* EN: width 32, height 16, 16x16 blocks. Each length includes flags + byte.
     * RU: ширина 32, высота 16, блоки 16x16. Длина содержит флаги и байт данных.
     */
    const unsigned char valid[] = {0, 32, 0, 16, 0, 0, 2, 0, 0, 0, 2, 0x10, 0};
    unsigned char frame[sizeof(valid) + 1];
    size_t i;
    if (!fvm_screen2_packet_is_key(valid, sizeof(valid)) ||
        fvm_screen2_packet_is_key(NULL, sizeof(valid)))
    {
        fprintf(stderr, "ScreenVideo2 key or null classification failed\n");
        return 1;
    }
    for (i = 0; i < sizeof(valid); ++i)
    {
        if (fvm_screen2_packet_is_key(valid, i))
        {
            fprintf(stderr, "Accepted truncated packet of %lu bytes\n", (unsigned long)i);
            return 1;
        }
    }
    memcpy(frame, valid, sizeof(valid));
    frame[sizeof(valid)] = 0;
    if (fvm_screen2_packet_is_key(frame, sizeof(frame)))
    {
        return 1;
    }
    for (i = 1; i < 8; ++i)
    {
        frame[11] = (unsigned char)(0x10u | i);
        if (fvm_screen2_packet_is_key(frame, sizeof(valid)))
        {
            fprintf(stderr, "Accepted dependent block flag %lu\n", (unsigned long)i);
            return 1;
        }
    }
    memcpy(frame, valid, sizeof(valid));
    frame[10] = 0;
    if (fvm_screen2_packet_is_key(frame, sizeof(valid)))
    {
        return 1;
    }
    memcpy(frame, valid, sizeof(valid));
    frame[4] = 1;
    if (fvm_screen2_packet_is_key(frame, sizeof(valid)))
    {
        return 1;
    }
    puts("ScreenVideo2 key classification passed");
    return 0;
}
