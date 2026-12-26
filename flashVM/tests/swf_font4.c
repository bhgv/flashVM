/* Copyright (c) 2026 bhgv
 * EN: Check malformed tags, feature admission and CFF shaping without system fonts.
 * RU: Проверить неверные теги, допуск и шейпинг CFF без системных шрифтов.
 */
#include "flashvm/swf_font4.h"
#include "flashvm/text_layout.h"
#include <stdio.h>
#include <string.h>

static const unsigned char body[] = { /* Tag body plus generated face / Тело тега и собственный шрифт. */
    42, 0, 7, 'F', 'V', 'M', 0,
#include "fixtures/avm2/font4/face.inc"
};


/* EN: Demand expected failure and cleared outputs for a borrowed tag of size bytes.
 * RU: Проверить ожидаемую ошибку и сброс полей для заимствованного тега длины size. */
static int rejected(const unsigned char *tag, size_t size, double pixels, FVM_Result expected)
{
    FVM_SWFFont4 face;
    FVM_Result status;
    memset(&face, 1, sizeof(face));
    status = fvm_swf_font4_open(tag, size, pixels, &face);
    if (status == FVM_OK)
    {
        fvm_font_destroy(face.font);
        return 0;
    }
    return status == expected && !face.font && !face.id && !face.name && !face.bold && !face.italic;
}


/* EN: Check SWF metadata, table extents, duplicate tags and unsupported device faces.
 * RU: Проверить поля SWF, границы и дубликаты таблиц и отказ для системных шрифтов. */
static int malformed(void)
{
    unsigned char data[sizeof(body)];
    size_t i;
    const unsigned char device[] = {1, 0, 0, 'X', 0};
    if (fvm_swf_font4_open(body, sizeof(body), 12, 0) != FVM_INVALID_ARGUMENT ||
        !rejected(0, sizeof(body), 12, FVM_INVALID_ARGUMENT) ||
        !rejected(body, sizeof(body), 0, FVM_INVALID_ARGUMENT) ||
        !rejected(body, sizeof(body), 4097, FVM_INVALID_ARGUMENT) ||
        !rejected(device, sizeof(device), 12, FVM_UNSUPPORTED))
    {
        return 0;
    }
    for (i = 0; i < 20; ++i)
    {
        if (!rejected(body, i, 12, FVM_INVALID_ARGUMENT))
        {
            return 0;
        }
    }
    memcpy(data, body, sizeof(data));
    data[2] = 8;
    if (!rejected(data, sizeof(data), 12, FVM_INVALID_ARGUMENT))
    {
        return 0;
    }
    data[2] = 7;
    data[3] = 255;
    if (!rejected(data, sizeof(data), 12, FVM_INVALID_ARGUMENT))
    {
        return 0;
    }
    memcpy(data, body, sizeof(data));
    memcpy(data + 19, data + 35, 4);
    if (!rejected(data, sizeof(data), 12, FVM_INVALID_ARGUMENT))
    {
        return 0;
    }
    memcpy(data, body, sizeof(data));
    memset(data + 27, 255, 4);
    return rejected(data, sizeof(data), 12, FVM_INVALID_ARGUMENT);
}


/* EN: Release input and font in turn, then inspect independent glyphs, lines and paths.
 * RU: Освободить вход и шрифт по очереди, затем проверить глифы, строки и контуры. */
static int layout(void)
{
#ifdef FVM_HAS_FONTS
    unsigned char copy[sizeof(body)];
    FVM_SWFFont4 face;
    FVM_TextLayout *lines = 0;
    FVM_TextLayoutMetrics metrics;
    FVM_Path *path = 0;
    int passed;
    memcpy(copy, body, sizeof(copy));
    if (fvm_swf_font4_open(copy, sizeof(copy), 20, &face) != FVM_OK)
    {
        return 0;
    }
    passed = face.id == 42 && face.bold && face.italic && !strcmp(face.name, "FVM");
    memset(copy, 0, sizeof(copy));
    passed = passed && fvm_font_char(face.font, 65) == 1 && fvm_font_char(face.font, 0x411) == 2 &&
        fvm_font_char(face.font, 0x1f7e5) == 2 && !fvm_font_char(face.font, 90) &&
        fvm_text_layout_create(face.font, "A\n\320\221", 4, 0, &lines) == FVM_OK;
    fvm_font_destroy(face.font);
    passed = passed && fvm_text_layout_metrics(lines, &metrics) == FVM_OK &&
        metrics.line_count == 2 && metrics.glyph_count == 2 && metrics.advance_width == 12 &&
        fvm_text_layout_path(lines, &path) == FVM_OK;
    fvm_text_layout_destroy(lines);
    passed = passed && fvm_path_count(path) >= 7;
    fvm_path_destroy(path);
    return passed;
#else
    return rejected(body, sizeof(body), 20, FVM_UNSUPPORTED);
#endif
}


/* EN: Report the failing stage to CTest and exit nonzero on any mismatch.
 * RU: Сообщить CTest этап сбоя и вернуть ненулевой код при несовпадении. */
int main(void)
{
    if (!malformed())
    {
        fprintf(stderr, "DefineFont4 rejection contract failed\n");
        return 1;
    }
    if (!layout())
    {
        fprintf(stderr, "DefineFont4 ownership or shaping failed\n");
        return 1;
    }
    return 0;
}
