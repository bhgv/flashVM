/* Copyright (c) 2026 bhgv
 * EN: Shared SWF record cursors and character relocation for SWC linking.
 * RU: Курсоры записей SWF и перенумерация символов при связывании SWC.
 */
#ifndef SWL_SWC_TAGS_H
#define SWL_SWC_TAGS_H
#include "internal.h"

#define SWL_CHARACTER_COUNT 65536U /* UI16 character dictionary. / Словарь символов UI16. */

enum SwlWireCode
{
    WireEnd = 0,          /* End of a tag stream. */
    WireFrame = 1,        /* ShowFrame. */
    WireShape = 2,        /* DefineShape. */
    WirePlace = 4,        /* PlaceObject. */
    WireRemove = 5,       /* RemoveObject. */
    WireFont = 10,        /* DefineFont. */
    WireText = 11,        /* DefineText. */
    WireFontInfo = 13,    /* DefineFontInfo. */
    WireSound = 14,       /* DefineSound. */
    WireButtonSound = 17, /* DefineButtonSound. */
    WireStartSound = 15,  /* Timeline sound by ID. */
    WireLossless = 20,    /* DefineBitsLossless. */
    WireJpeg2 = 21,       /* DefineBitsJPEG2. */
    WireShape2 = 22,      /* DefineShape2. */
    WirePlace2 = 26,      /* PlaceObject2. */
    WireRemove2 = 28,     /* RemoveObject2. */
    WireShape3 = 32,      /* DefineShape3. */
    WireText2 = 33,       /* DefineText2. */
    WireJpeg3 = 35,       /* DefineBitsJPEG3. */
    WireLossless2 = 36,   /* DefineBitsLossless2. */
    WireEditText = 37,    /* DefineEditText. */
    WireButton2 = 34,     /* DefineButton2 with no AVM1 bytecode. */
    WireSprite = 39,      /* DefineSprite. */
    WireLabel = 43,       /* FrameLabel. */
    WireMorph = 46,       /* DefineMorphShape. */
    WireFont2 = 48,       /* DefineFont2. */
    WireExports = 56,     /* ExportAssets names from the original art import. */
    WireVideo = 60,       /* DefineVideoStream. */
    WireVideoFrame = 61,  /* VideoFrame. */
    WireFontInfo2 = 62,   /* DefineFontInfo2. */
    WireAttributes = 69, /* FileAttributes. */
    WirePlace3 = 70,      /* PlaceObject3. */
    WireFontZones = 73,   /* DefineFontAlignZones. */
    WireTextSettings = 74,/* CSMTextSettings. */
    WireFont3 = 75,       /* DefineFont3. */
    WireSymbolClass = 76, /* SymbolClass. */
    WireScalingGrid = 78, /* DefineScalingGrid. */
    WireAbc = 82,         /* DoABC. */
    WireShape4 = 83,      /* DefineShape4. */
    WireMorph2 = 84       /* DefineMorphShape2. */
};

typedef struct
{
    size_t start;                    /* Offset of the short or long header. */
    const unsigned char *data;      /* Borrowed payload. / Данные тега. */
    size_t size;                     /* Payload size in bytes. */
    unsigned code;                   /* SWF tag code. / Номер тега. */
} SwlWireTag;

/* EN: Advance past one bounded tag in a borrowed root or sprite stream.
 * RU: Прочитать ограниченный тег заимствованного корня или спрайта. */
int swl_wire_tag(const unsigned char *data, size_t size, size_t *at, SwlWireTag *tag);

/* EN: Find the first tag after RECT, rate and frame count in a borrowed body.
 * RU: Найти первый тег после RECT, частоты и числа кадров тела SWF. */
int swl_wire_start(const unsigned char *body, size_t size, size_t *at);

/* EN: Read a checked UI16 and update a borrowed mapped character reference.
 * RU: Прочитать UI16 и перенумеровать ссылку на символ. */
unsigned swl_wire_word(const unsigned char *data);
int swl_wire_relocate(unsigned char *data, size_t size, const uint16_t *map);

/* EN: Classify resources and character definitions handled by the SWC linker.
 * RU: Опознать ресурсы и определения символов, поддержанные линкером SWC. */
int swl_wire_definition(unsigned tag);
int swl_wire_resource(unsigned tag);

/* EN: Borrow one name from a SymbolClass record. Advance its byte cursor.
 * RU: Заимствовать имя из SymbolClass и передвинуть курсор записи. */
int swl_wire_symbol(const SwlWireTag *tag, size_t *at, unsigned *id, const char **name);

/* EN: Relocate character IDs in bitmap fills without interpreting edge geometry.
 * RU: Перенумеровать ID растровых заливок без вычисления геометрии рёбер. */
int swl_wire_shape(unsigned code, unsigned char *data, size_t size, const uint16_t *map);

/* EN: Relocate bitmap references in a morph's paired fills and strokes.
 * RU: Перенумеровать растры в парных заливках и штрихах морфинга. */
int swl_wire_morph(unsigned code, unsigned char *data, size_t size, const uint16_t *map);


/* EN: Relocate each visual state of an actionless DefineButton2.
 * RU: Перенумеровать элементы всех состояний DefineButton2 без действий. */
int swl_wire_button2(unsigned char *data, size_t size, const uint16_t *map);

/* EN: Relocate the sound IDs after the tag's already remapped button ID.
 * RU: Перенумеровать ID звуков после уже перенумерованного ID кнопки. */
int swl_wire_button_sound(unsigned char *data, size_t size, const uint16_t *map, const unsigned char *types);


/* EN: Relocate font references within a static or authored editable text definition.
 * RU: Перенумеровать ссылки на шрифты внутри статического или редактируемого текста. */
int swl_wire_text(unsigned code, unsigned char *data, size_t size, const uint16_t *map,
    const unsigned char *types);
#endif
