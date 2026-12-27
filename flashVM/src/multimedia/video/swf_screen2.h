/* Copyright (c) 2026 bhgv
 * EN: Classify self-contained ScreenVideo2 packets for native decoder adapters.
 * RU: Определять независимые пакеты ScreenVideo2 для нативных декодеров.
 */
#ifndef FVM_SWF_SCREEN2_H
#define FVM_SWF_SCREEN2_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Inspect size bytes at data; return 1 for a complete self-contained frame,
 * 0 for a dependent or malformed frame. No allocation, decompression or mutation.
 * RU: Проверить size байтов data; 1 для полного независимого кадра,
 * 0 для зависимого или ошибочного. Без выделения, распаковки или изменения данных.
 */
int fvm_screen2_packet_is_key(const unsigned char *data, size_t size);

#ifdef __cplusplus
}
#endif

#endif
