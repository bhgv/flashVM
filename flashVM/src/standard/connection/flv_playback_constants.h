/* Copyright (c) 2026 bhgv
 * EN: FLV framing, script-data and video packet fields.
 * RU: Поля контейнера FLV, данных сценария и видеопакетов.
 */
#ifndef FVM_FLV_PLAYBACK_CONSTANTS_H
#define FVM_FLV_PLAYBACK_CONSTANTS_H /* Guard the private FLV wire constants. */

#define FVM_FLV_VERSION 1U            /* Legacy FLV container version. */
#define FVM_FLV_HEADER_BYTES 9U       /* Signature, version, flags and data offset. */
#define FVM_FLV_BACK_LINK_BYTES 4U    /* Big-endian PreviousTagSize. */
#define FVM_FLV_TAG_HEADER_BYTES 11U  /* Type, size, timestamp and stream ID. */
#define FVM_FLV_TAG_AUDIO 8U          /* Audio record carrying an FLV codec selector. */
#define FVM_FLV_TAG_VIDEO 9U          /* Video record carrying an FLV codec selector. */
#define FVM_FLV_TAG_SCRIPT 18U        /* Script data record with an AMF0 event name. */
#define FVM_FLV_CODEC_MASK 0x0fU      /* Low codec nibble in the media descriptor. */
#define FVM_FLV_FRAME_SHIFT 4U        /* High picture-type nibble. */
#define FVM_FLV_KEYFRAME 1U           /* Independently decodable picture. */
#define FVM_FLV_INTERFRAME 2U         /* Picture with references to prior pixels. */
#define FVM_FLV_DISPOSABLE 3U         /* Interframe marked disposable by the author. */
#define FVM_FLV_SCREEN_HEADER_BYTES 4U /* Packed ScreenVideo picture dimensions. */
#define FVM_FLV_VP6_ADJUSTMENT_BYTES 1U /* Packed right and bottom crop precedes a VP6 packet. */
#define FVM_FLV_SHORT_STRING_BYTES 3U /* AMF0 short-string marker and byte count. */
#define FVM_FLV_SCREEN_EXTENT 0x0fffU /* Low twelve bits of a ScreenVideo size descriptor. */

#endif
