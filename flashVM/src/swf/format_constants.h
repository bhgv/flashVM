/* FlashVM: SWF tag identifiers and version compatibility boundaries. */
#ifndef FVM_SWF_FORMAT_CONSTANTS_H
#define FVM_SWF_FORMAT_CONSTANTS_H /* Header guard. */
/* SWF end tag identifier. */
#define FVM_SWF_TAG_END 0U
/* SWF show frame tag identifier. */
#define FVM_SWF_TAG_SHOW_FRAME 1U
/* SWF define shape tag identifier. */
#define FVM_SWF_TAG_DEFINE_SHAPE 2U
/* SWF place object tag identifier. */
#define FVM_SWF_TAG_PLACE_OBJECT 4U
/* SWF remove object tag identifier. */
#define FVM_SWF_TAG_REMOVE_OBJECT 5U
/* SWF define bits tag identifier. */
#define FVM_SWF_TAG_DEFINE_BITS 6U
/* SWF jpeg tables tag identifier. */
#define FVM_SWF_TAG_JPEG_TABLES 8U
/* SWF set background color tag identifier. */
#define FVM_SWF_TAG_SET_BACKGROUND_COLOR 9U
/* SWF do action tag identifier. */
#define FVM_SWF_TAG_DO_ACTION 12U
/* SWF root event sound definition tag identifier. */
#define FVM_SWF_TAG_DEFINE_SOUND 14U
/* SWF define bits lossless tag identifier. */
#define FVM_SWF_TAG_DEFINE_BITS_LOSSLESS 20U
/* SWF define bits jpeg2 tag identifier. */
#define FVM_SWF_TAG_DEFINE_BITS_JPEG2 21U
/* SWF define shape2 tag identifier. */
#define FVM_SWF_TAG_DEFINE_SHAPE2 22U
/* SWF place object2 tag identifier. */
#define FVM_SWF_TAG_PLACE_OBJECT2 26U
/* SWF remove object2 tag identifier. */
#define FVM_SWF_TAG_REMOVE_OBJECT2 28U
/* SWF define shape3 tag identifier. */
#define FVM_SWF_TAG_DEFINE_SHAPE3 32U
/* SWF define bits jpeg3 tag identifier. */
#define FVM_SWF_TAG_DEFINE_BITS_JPEG3 35U
/* SWF define bits lossless2 tag identifier. */
#define FVM_SWF_TAG_DEFINE_BITS_LOSSLESS2 36U
/* SWF define sprite tag identifier. */
#define FVM_SWF_TAG_DEFINE_SPRITE 39U
#define FVM_SWF_TAG_PRODUCT_INFO 41U /* Fixed compiler provenance record, used by Flex. */
#define FVM_SWF_PRODUCT_INFO_BYTES 26U /* Product, edition, version, build and compile date. */
/* SWF frame label tag identifier. */
#define FVM_SWF_TAG_FRAME_LABEL 43U
/* SWF export assets tag identifier. */
#define FVM_SWF_TAG_EXPORT_ASSETS 56U
#define FVM_SWF_TAG_IMPORT_ASSETS 57U /* SWF 5 external linkage definitions. */
#define FVM_SWF_TAG_IMPORT_ASSETS2 71U /* SWF 8 import, with two reserved bytes. */
/* SWF do init action tag identifier. */
#define FVM_SWF_TAG_DO_INIT_ACTION 59U
/* SWF file attributes tag identifier. */
#define FVM_SWF_TAG_FILE_ATTRIBUTES 69U
/* SWF 8 extended display-list placement. */
#define FVM_SWF_TAG_PLACE_OBJECT3 70U
#define FVM_SWF_PLACE_MOVE 0x01U           /* Update the existing instance at depth. */
#define FVM_SWF_PLACE_CHARACTER 0x02U      /* A dictionary character ID follows the depth. */
#define FVM_SWF_PLACE_MATRIX 0x04U         /* The record supplies a transformation. */
#define FVM_SWF_PLACE_COLOR 0x08U          /* The record supplies an RGBA transformation. */
#define FVM_SWF_PLACE_RATIO 0x10U          /* The record supplies a morph ratio. */
#define FVM_SWF_PLACE_NAME 0x20U           /* The record supplies an instance name. */
#define FVM_SWF_PLACE3_FILTERS 0x01U       /* A counted filter list follows the base fields. */
#define FVM_SWF_PLACE3_BLEND 0x02U         /* An explicit blend subtype follows the filter list. */
#define FVM_SWF_PLACE3_BITMAP_CACHE 0x04U  /* One bitmap cache hint byte. */
#define FVM_SWF_PLACE3_CLASS 0x08U         /* Class linkage in the extended object header. */
#define FVM_SWF_PLACE3_IMAGE 0x10U         /* Image linkage in the extended object header. */
#define FVM_SWF_PLACE3_RESERVED 0xe0U      /* Reserved placement bits in SWF 8. */
#define FVM_SWF_PLACE3_BLEND_NORMAL 1U    /* Both zero and one encode normal blending. */
#define FVM_SWF_PLACE3_BLEND_LAST 14U     /* Larger blend values are reserved. */
/* SWF metadata tag identifier. */
#define FVM_SWF_TAG_METADATA 77U
/* SWF 8 shape definition with edge bounds and extended gradient records. */
#define FVM_SWF_TAG_DEFINE_SHAPE4 83U
#define FVM_SWF_TAG_DEFINE_FONT4 91U /* SWF 10 OpenType CFF / Шрифт CFF для FTE. */
#define FVM_SWF_TAG_DEFINE_BITS_JPEG4 90U /* SWF 10 image, alpha and deblocking hint. */
#define FVM_SWF_TAG_DEFINE_SCENE_AND_FRAME_LABEL_DATA 86U /* SWF 9 root scene names and frame labels. */
/* Shape4 header bits reserved by SWF 8 (including the later SWF 10 winding flag). */
#define FVM_SWF_SHAPE4_RESERVED_MASK 0xfcU
#define FVM_SWF_SHAPE4_WINDING 0x04U /* SWF 10 nonzero fill winding flag. */
/* Gradient header bit layout shared by GRADIENT and FOCALGRADIENT. */
#define FVM_SWF_GRADIENT_SPREAD_SHIFT 6U
/* Interpolation selector starts above the low stop-count nibble. */
#define FVM_SWF_GRADIENT_INTERPOLATION_SHIFT 4U
/* Each selector occupies two bits. */
#define FVM_SWF_GRADIENT_MODE_MASK 3U
/* Low four bits hold the number of gradient records. */
#define FVM_SWF_GRADIENT_COUNT_MASK 15U
/* Width of each LINESTYLE2 cap/join discriminator. */
#define FVM_SWF_LINESTYLE_KIND_BITS 2U
#define FVM_SWF_LINESTYLE_SCALE_BITS 2U /* NoHScaleFlag followed by NoVScaleFlag. */
/* Width of the mandatory zero LINESTYLE2 reserved field. */
#define FVM_SWF_LINESTYLE_RESERVED_BITS 5U
/* LINESTYLE2 round cap and round join discriminator. */
#define FVM_SWF_LINESTYLE_ROUND 0U
/* LINESTYLE2 bevel join discriminator. */
#define FVM_SWF_LINESTYLE_BEVEL 1U
#define FVM_SWF_LINESTYLE_MITER 2U /* Join followed by an unsigned 8.8 miter limit. */
#define FVM_SWF_LINESTYLE_MITER_SCALE 256.0 /* Encoded units per authored miter factor. */
/* Invalid cap/join discriminator, distinct from supported-but-unimplemented styles. */
#define FVM_SWF_LINESTYLE_RESERVED_KIND 3U
/* Maximum stop count in DefineShape/2/3, independent of the file version. */
#define FVM_SWF_LEGACY_GRADIENT_MAX_STOPS 8U
/* Signed little-endian FIXED8 encoding for a focal position. */
#define FVM_SWF_FOCAL_SIGN 0x8000UL
/* Modulus used for portable sign extension of the two-byte record. */
#define FVM_SWF_FOCAL_MODULUS 0x10000UL
/* Number of encoded units per normalized focal coordinate. */
#define FVM_SWF_FOCAL_SCALE 256.0
/* SWF version 1 compatibility boundary. */
#define FVM_SWF_VERSION_1 1U
/* SWF version 2 compatibility boundary. */
#define FVM_SWF_VERSION_2 2U
/* SWF version 3 compatibility boundary. */
#define FVM_SWF_VERSION_3 3U
/* SWF version 4 compatibility boundary. */
#define FVM_SWF_VERSION_4 4U
/* SWF version 5 compatibility boundary. */
#define FVM_SWF_VERSION_5 5U
/* SWF version 6 compatibility boundary. */
#define FVM_SWF_VERSION_6 6U
/* SWF version 7 compatibility boundary. */
#define FVM_SWF_VERSION_7 7U
/* SWF version 8 compatibility boundary. */
#define FVM_SWF_VERSION_8 8U
#define FVM_SWF_VERSION_9 9U
#define FVM_SWF_VERSION_10 10U /* First Vector specializations and domain memory. */
#define FVM_SWF_VERSION_11 11U /* Player 10.2 container / Контейнер 10.2. */
#define FVM_SWF_VERSION_12 12U /* Player 10.3 container / Контейнер 10.3. */
#define FVM_SWF_VERSION_13 13U /* Player 11.0 container / Контейнер 11.0. */
#define FVM_SWF_VERSION_14 14U /* Player 11.1 container / Контейнер 11.1. */
#define FVM_SWF_VERSION_15 15U /* Player 11.2 container / Контейнер 11.2. */
#define FVM_SWF_VERSION_16 16U /* Player 11.3 container / Контейнер 11.3. */
#define FVM_SWF_VERSION_17 17U /* Player 11.4 container / Контейнер 11.4. */
#define FVM_SWF_VERSION_18 18U /* Player 11.5 container / Контейнер 11.5. */
#define FVM_SWF_VERSION_19 19U /* Player 11.6 container / Контейнер 11.6. */
#define FVM_SWF_VERSION_20 20U /* Player 11.7 container / Контейнер 11.7. */
#define FVM_SWF_VERSION_21 21U /* Player 11.8 container / Контейнер 11.8. */
#define FVM_SWF_VERSION_22 22U /* Player 11.9 container / Контейнер 11.9. */
#define FVM_SWF_VERSION_23 23U /* Player 12 container / Контейнер 12. */
#define FVM_SWF_VERSION_24 24U /* Player 13 container / Контейнер 13. */
#define FVM_SWF_VERSION_25 25U /* Player 14 container / Контейнер 14. */
#define FVM_SWF_VERSION_26 26U /* Player 15 container / Контейнер 15. */
#define FVM_SWF_VERSION_27 27U /* Player 16 container / Контейнер 16. */
#define FVM_SWF_VERSION_28 28U /* Player 17 container / Контейнер 17. */
#define FVM_SWF_VERSION_29 29U /* Player 18 container / Контейнер 18. */
#define FVM_SWF_VERSION_30 30U /* Player 19 container / Контейнер 19. */
#define FVM_SWF_VERSION_31 31U /* Player 20 container / Контейнер 20. */
#define FVM_SWF_VERSION_32 32U /* Player 21 container / Контейнер 21. */
#define FVM_SWF_VERSION_33 33U /* Player 22 container / Контейнер 22. */
#define FVM_SWF_VERSION_34 34U /* Player 23 container / Контейнер 23. */
#define FVM_SWF_VERSION_35 35U /* Player 24 container / Контейнер 24. */
#define FVM_SWF_VERSION_36 36U /* Player 25 container / Контейнер 25. */
#define FVM_SWF_VERSION_37 37U /* Player 26 container / Контейнер 26. */
#define FVM_SWF_VERSION_38 38U /* Player 27 container / Контейнер 27. */
#define FVM_SWF_VERSION_39 39U /* Player 28 container / Контейнер 28. */
#define FVM_SWF_VERSION_40 40U /* Player 29 container / Контейнер 29. */
#define FVM_SWF_VERSION_41 41U /* Player 30 container / Контейнер 30. */
#define FVM_SWF_VERSION_42 42U /* Player 31 container / Контейнер 31. */
#define FVM_SWF_VERSION_43 43U /* Player 32 container / Контейнер 32. */
/* Solid fill style discriminator. */
#define FVM_SWF_FILL_SOLID 0x00U
/* Linear gradient fill style. */
#define FVM_SWF_FILL_LINEAR_GRADIENT 0x10U
/* Radial gradient fill style. */
#define FVM_SWF_FILL_RADIAL_GRADIENT 0x12U
/* SWF 8 radial fill with an explicit signed FIXED8 focal position. */
#define FVM_SWF_FILL_FOCAL_GRADIENT 0x13U
/* Smoothed repeating bitmap fill. */
#define FVM_SWF_FILL_BITMAP_REPEAT 0x40U
/* Smoothed clipped bitmap fill. */
#define FVM_SWF_FILL_BITMAP_CLIPPED 0x41U
/* Unsmooth/repeating bitmap fill available under the newer version policy. */
#define FVM_SWF_FILL_BITMAP_REPEAT_NEAREST 0x42U
/* Unsmooth/clipped bitmap fill available under the newer version policy. */
#define FVM_SWF_FILL_BITMAP_CLIPPED_NEAREST 0x43U
/* Lossless bitmap format using a palette and indexed pixels. */
#define FVM_SWF_LOSSLESS_COLORMAP 3U
/* Lossless bitmap format using packed 15-bit RGB pixels. */
#define FVM_SWF_LOSSLESS_RGB15 4U
/* Lossless bitmap format using 32-bit RGB/ARGB storage. */
#define FVM_SWF_LOSSLESS_RGB32 5U
/* Low six tag-header bits encode a short length or the long-length sentinel. */
#define FVM_SWF_TAG_LENGTH_MASK 63U
/* Tag identifier starts after the six short-length bits. */
#define FVM_SWF_TAG_CODE_SHIFT 6U
/* Mark an SWF as protected from import for editing. */
#define FVM_SWF_TAG_PROTECT 24U
/* Declare the movie's requested recursion depth and script timeout. */
#define FVM_SWF_TAG_SCRIPT_LIMITS 65U
/* Set the tab order of an instance already placed at a SWF depth. */
#define FVM_SWF_TAG_SET_TAB_INDEX 66U
#define FVM_SWF_TAB_INDEX_BYTES 4U /* Depth and tab index are each UI16. */
#define FVM_SWF_TAB_INDEX_MAX 65535U /* Largest authored tab index. */
/* ScriptLimits has two little-endian UI16 fields. */
#define FVM_SWF_SCRIPT_LIMITS_BYTES 4U
/* Authoring debugger password tag (legacy form). */
#define FVM_SWF_TAG_ENABLE_DEBUGGER 58U
/* Opaque authoring debugger identifier tag. */
#define FVM_SWF_TAG_DEBUG_ID 63U
/* Authoring debugger password tag with a reserved UI16 prefix. */
#define FVM_SWF_TAG_ENABLE_DEBUGGER2 64U
/* DebugID is exactly one 128-bit opaque identifier. */
#define FVM_SWF_DEBUG_ID_BYTES 16U
/* EnableDebugger2 begins with a reserved UI16, ignored by playback. */
#define FVM_SWF_DEBUGGER2_PREFIX_BYTES 2U
/* FileAttributes contains one UI32 flag word. */
#define FVM_SWF_FILE_ATTRIBUTES_BYTES 4U
/* Valid FileAttributes bits in the supported SWF layouts. */
#define FVM_SWF_FILE_ATTRIBUTES_VALID_FLAGS 0x79UL
/* Metadata is the neutral document capability supported by this loader. */
#define FVM_SWF_FILE_ATTRIBUTES_METADATA 0x10UL
/* A local movie requests network access through the embedding host's policy. */
#define FVM_SWF_FILE_ATTRIBUTES_NETWORK 0x01UL
#define FVM_SWF_FILE_ATTRIBUTES_AS3 0x08UL /* Selects ABC instead of AVM1. */
#define FVM_SWF_FILE_ATTRIBUTES_GPU 0x20UL /* SWF 10 request for GPU compositing when available. */
#define FVM_SWF_FILE_ATTRIBUTES_DIRECT_BLIT 0x40UL /* SWF 10 request for accelerated blitting when available. */
#define FVM_SWF_FILE_ATTRIBUTES_RENDER_HINTS (FVM_SWF_FILE_ATTRIBUTES_GPU | FVM_SWF_FILE_ATTRIBUTES_DIRECT_BLIT)
#define FVM_SWF_TAG_SYMBOL_CLASS 76U /* Map character IDs to AS3 classes. */
#define FVM_SWF_TAG_DO_ABC_DEFINE 72U /* Legacy tag containing bare ABC. */
#define FVM_SWF_TAG_DO_ABC 82U /* Flags and terminated name followed by ABC. */
#define FVM_SWF_ABC_MIN_VERSION FVM_SWF_VERSION_9 /* Earliest SWF with AVM2 scripts. */
#define FVM_SWF_AVM1_PLAYBACK_MAX_VERSION FVM_SWF_VERSION_9 /* AVM1 library and connection profile. */
#define FVM_SWF_AVM2_PLAYBACK_MAX_VERSION FVM_SWF_VERSION_43 /* Verified ABC/tag subset / Проверенное подмножество. */
#define FVM_SWF_SCENE_PLAYBACK_MAX_VERSION FVM_SWF_VERSION_43 /* Timeline and retained scene metadata. */
/* Flags represented in the root document without enabling new host operations. */
#define FVM_SWF_FILE_ATTRIBUTES_PLAYBACK_FLAGS (FVM_SWF_FILE_ATTRIBUTES_METADATA | FVM_SWF_FILE_ATTRIBUTES_NETWORK)
#endif
