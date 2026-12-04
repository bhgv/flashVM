/* Copyright (c) 2026 bhgv
 * EN: FLV-specific audio timeline bounds and descriptor meanings.
 * RU: Пределы звуковой шкалы FLV и поля звукового дескриптора.
 */
#ifndef FVM_FLV_AUDIO_CONSTANTS_H
#define FVM_FLV_AUDIO_CONSTANTS_H /* Guard the private descriptor and buffering limits. */

#define FVM_FLV_AUDIO_PCM_NATIVE 0U       /* PCM in the legacy host byte order. */
#define FVM_FLV_AUDIO_ADPCM 1U            /* SWF adaptive DPCM with no explicit frame count. */
#define FVM_FLV_AUDIO_MP3 2U              /* Complete MPEG Layer-III access units. */
#define FVM_FLV_AUDIO_PCM_LE 3U           /* Little-endian PCM (8-bit samples remain unsigned). */
#define FVM_FLV_AUDIO_NELLYMOSER_16K 4U   /* Mono Asao at a fixed 16 kHz. */
#define FVM_FLV_AUDIO_NELLYMOSER_8K 5U    /* Mono Asao at a fixed 8 kHz. */
#define FVM_FLV_AUDIO_NELLYMOSER 6U       /* Mono Asao at the FLV descriptor rate. */
#define FVM_FLV_AUDIO_NELLYMOSER_RATE_16K 16000U /* Effective frequency of format 4. */
#define FVM_FLV_AUDIO_NELLYMOSER_RATE_8K 8000U   /* Effective frequency of format 5. */
#define FVM_FLV_AUDIO_AAC 10U             /* AAC configuration and raw access units. */
#define FVM_FLV_AUDIO_AAC_CONFIG 0U       /* AAC packet carries AudioSpecificConfig. */
#define FVM_FLV_AUDIO_AAC_RAW 1U          /* AAC packet carries one raw access unit. */
#define FVM_FLV_AUDIO_MP3_8K 14U           /* Reserved FLV identifier used for 8 kHz MPEG audio. */
#define FVM_FLV_AUDIO_HEADER_BYTES 1U      /* One audio descriptor before every supported payload. */
#define FVM_FLV_AUDIO_MP3_8K_RATE 8000U   /* Exact effective rate of format 14. */
#define FVM_FLV_AUDIO_CLOCK 1000.0         /* Timestamp units per second. */
#define FVM_FLV_AUDIO_JITTER_MS 1.0        /* Round a timestamp within one millisecond to contiguous PCM. */
#define FVM_FLV_AUDIO_PCM_BYTES (16UL * 1024UL * 1024UL) /* Maximum native PCM retained by one stream. */
#define FVM_FLV_AUDIO_SLICE_DIVISOR 4U     /* One prepared voice holds at most one quarter second. */
#define FVM_FLV_AUDIO_LIVE_SLICE_DIVISOR 10U /* Bound one pre-EOF voice to one tenth second. */
#define FVM_FLV_AUDIO_SYNC_DIVISOR 20U      /* Correct source drift outside 50 ms of scheduling jitter. */
#define FVM_FLV_AUDIO_LOOKAHEAD_DIVISOR 5U /* Keep up to 200 ms ready in one continuously refilled voice. */
#define FVM_FLV_AUDIO_WORK_BLOCK 256U     /* Charge work in spans of converted PCM frames. */
#endif
