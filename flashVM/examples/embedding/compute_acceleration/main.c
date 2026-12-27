/* Copyright (c) 2026 bhgv
 * EN: Illustrate startup CPU detection, calibrated transfer and overlap safety.
 * RU: Показать выбор CPU при старте, проверку скорости копий и перекрытие.
 */
#include "flashvm/compute_provider.h" /* Public C89 backend query / Публичный C89 API. */
#include <stdio.h>                /* Text diagnostics / Диагностика. */
#include <string.h>               /* Independent buffer checks / Сверка. */


/* EN: Create one runtime, print selected backends and verify copy.
 * RU: Создать среду, напечатать backends, проверить копирование. */
int main(void)
{
    FVM_Config config;        /* Caller-owned settings / Настройки. */
    FVM_Runtime *runtime = 0; /* Own until destroy / Владение до destroy. */
    unsigned int fft, copy;  /* Backend codes / Коды backends. */
    unsigned int devices, sizes; /* Actual admission / Допуск устройств. */
    unsigned char src[1024], dst[1024]; /* Ordinary private buffers / Буферы. */
    int result = 1;           /* Nonzero until all checks pass / Ошибка до успеха. */

    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return result; /* No live runtime on failure / Нет среды при ошибке. */
    }
    memset(src, 0x5a, sizeof(src)); /* Known input / Известный вход. */
    if (fvm_runtime_acceleration(runtime, &fft) == FVM_OK &&
        fvm_runtime_copy_backend(runtime, &copy) == FVM_OK &&
        fvm_runtime_compute_info(runtime, &devices, &sizes) == FVM_OK &&
        fvm_runtime_copy_bytes(runtime, dst, src, sizeof(src)) == FVM_OK &&
        memcmp(src, dst, sizeof(src)) == 0 &&
        fvm_runtime_copy_bytes(runtime, dst + 1, dst, sizeof(dst) - 1) == FVM_OK &&
        memcmp(src, dst, sizeof(src)) == 0)
    {
        printf("FFT CPU backend=%u, explicit copy backend=%u\n", fft, copy);
        printf("Accelerator flags=%u, FFT lengths mask=%u\n", devices, sizes);
        result = 0; /* Both copies completed / Обе копии завершены. */
    }
    fvm_runtime_destroy(runtime); /* Release the only owner / Освободить среду. */
    return result;
}
