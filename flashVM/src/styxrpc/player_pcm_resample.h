/* Copyright (c) 2026 bhgv
 * EN: Native PCM box-filter conversion with a continuous rational sample grid.
 * RU: Преобразование PCM усреднением с непрерывной рациональной сеткой.
 */
#ifndef FVM_STYXRPC_PLAYER_PCM_RESAMPLE_H
#define FVM_STYXRPC_PLAYER_PCM_RESAMPLE_H

#include <stdint.h>
#include <stddef.h>


/* EN: Exact fractional output bin state, initialized to zero per capture epoch.
 * RU: Точное состояние дробной выходной ячейки, ноль на эпоху захвата. */
typedef struct FVM_PairedMicGrid
{
    uint64_t filled; /* Input-rate units covered by the current output bin. */
    int64_t sum;     /* Weighted S16 sum in that bin. */
} FVM_PairedMicGrid;


/* EN: Downmix one or two channels and convert on an exact rational grid.
 * src_rate >= dst_rate > 0, each <= 192000; capacity must cover all
 * completed bins. Retain the unfinished bin across calls, return output
 * count. Up to 1920 input frames; invalid format or insufficient capacity
 * returns zero without changing the grid. No allocation, I/O or VM.
 * RU: Свести один/два канала и преобразовать на точной рациональной сетке.
 * src_rate >= dst_rate > 0, обе <= 192000; capacity покрывает все полные
 * ячейки. Сохранять незавершённую ячейку, вернуть число выходных семплов.
 * До 1920 входных кадров; неверный формат/ёмкость дают ноль без изменения
 * сетки. Без выделения памяти, I/O, VM. */
size_t fvm_paired_mic_convert(FVM_PairedMicGrid *grid, const short *input,
    size_t frames, unsigned channels, unsigned src_rate, unsigned dst_rate,
    short *output, size_t capacity);

#endif
