/* Copyright (c) 2026 bhgv
 * EN: Bound optional codec work and FLV audio packet geometry.
 * RU: Пределы работы дополнительных кодеков и геометрии звуковых пакетов FLV.
 */
#ifndef FVM_FLV_CODEC_CONSTANTS_H
#define FVM_FLV_CODEC_CONSTANTS_H /* Guard decoder limits. */

#define FVM_FLV_AAC_MIN_CONFIG 2U              /* Smallest MPEG-4 AudioSpecificConfig. */
#define FVM_FLV_AAC_MAX_CONFIG 64U             /* Allow AAC extensions without unbounded extradata. */
#define FVM_FLV_AAC_MAX_PACKET (64U * 1024U)    /* Maximum counted AAC access unit sent to the SDK. */
#define FVM_FLV_AAC_MAX_SAMPLES 2048          /* Bound decoded frames including a doubled SBR block. */
#define FVM_FLV_CODEC_MAX_CHANNELS 2            /* Desktop sound mixers accept mono and stereo. */

#define FVM_FLV_NELLYMOSER_PACKET_BYTES 64U   /* One independently counted Asao block. */
#define FVM_FLV_NELLYMOSER_PACKET_FRAMES 256U /* PCM samples per mono Asao block. */
#define FVM_FLV_NELLYMOSER_MAX_FRAMES 8192    /* Bound one decoded native Asao packet. */
#define FVM_FLV_NELLYMOSER_MAX_PACKET (FVM_FLV_NELLYMOSER_MAX_FRAMES / FVM_FLV_NELLYMOSER_PACKET_FRAMES * \
                                      FVM_FLV_NELLYMOSER_PACKET_BYTES) /* Maximum counted Asao packet. */

#endif
