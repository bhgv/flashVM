/* Copyright (c) 2026 bhgv
 * EN: Shared clock units for the SWF context and the hosted player.
 * RU: Единицы часов SWF для контекста и настольного плеера.
 */
#ifndef FVM_SWF_FRAME_RATE_H
#define FVM_SWF_FRAME_RATE_H

#define FVM_SWF_RATE_SCALE 256.0            /* Fraction units per frame per second in the SWF header. */
#define FVM_SWF_FALLBACK_RATE_FIXED8 3072U  /* Zero header rate uses 12 frames per second. */
#define FVM_SWF_MILLISECONDS_PER_SECOND 1000.0 /* Convert frame rates to millisecond intervals. */
#define FVM_SWF_STAGE_MIN_RATE 0.01 /* Smallest writable Stage rate in frames per second. */
#define FVM_SWF_STAGE_MAX_RATE 1000.0 /* Largest writable Stage rate in frames per second. */

#endif
