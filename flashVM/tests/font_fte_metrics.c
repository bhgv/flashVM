/* Copyright (c) 2026 bhgv
 * EN: Check exact design metrics, missing values, scaling and NO_FONTS behavior.
 * RU: Проверить точные проектные метрики, отсутствие, масштабирование и NO_FONTS.
 */
#include "../src/capi/font_fte_metrics.h"
#include <stdio.h>
#include <string.h>

static const unsigned char original[] = { /* Original CFF fixture / Собственная фикстура CFF. */
#include "fixtures/avm2/font4/face.inc"
};


#ifdef FVM_HAS_FONTS
/* EN: Read big-endian scalar fields from known valid fixture table records.
 * RU: Прочитать big-endian скаляры из корректных записей таблиц фикстуры. */
static unsigned long read32(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
        ((unsigned long)p[2] << 8) | p[3];
}


/* EN: Set a two-byte table field without changing the source fixture.
 * RU: Записать двухбайтовое поле таблицы, не меняя исходную фикстуру. */
static void write16(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)(value >> 8);
    p[1] = (unsigned char)value;
}


/* EN: Set artificial OS/2 values on a private copy for deterministic arithmetic.
 * RU: Задать тестовые поля OS/2 в частной копии для точной арифметики. */
static int decorate(unsigned char *data)
{
    size_t i;
    const size_t count = (size_t)data[4] * 256 + data[5];
    for (i = 0; i < count; ++i)
    {
        const unsigned char *record = data + 12 + i * 16;
        if (!memcmp(record, "OS/2", 4))
        {
            unsigned long start = read32(record + 8);
            unsigned long length = read32(record + 12);
            unsigned char *table;
            if (start > sizeof(original) || length < 78 || length > sizeof(original) - start)
            {
                return 0;
            }
            table = data + start;
            write16(table + 12, 500); /* ySubscriptYSize. */
            write16(table + 16, 150); /* ySubscriptYOffset. */
            write16(table + 20, 600); /* ySuperscriptYSize. */
            write16(table + 24, 400); /* ySuperscriptYOffset. */
            write16(table + 26, 50);  /* yStrikeoutSize. */
            write16(table + 28, 250); /* yStrikeoutPosition. */
            write16(table + 72, 100); /* sTypoLineGap. */
            return 1;
        }
    }
    return 0;
}


/* EN: Check design fields at different sizes while scale ratios remain independent.
 * RU: Проверить поля при разных размерах и независимость коэффициентов. */
static int measured(void)
{
    unsigned char data[sizeof(original)];
    FVM_Font *font = 0;
    FVM_FTEFontMetrics metrics;
    int passed;
    if (fvm_font_read(original, sizeof(original), 0, 12, &font) != FVM_OK)
    {
        return 0;
    }
    passed = fvm_font_fte_metrics(font, 20, &metrics) == FVM_OK &&
        metrics.em_y == -16 && metrics.em_size == 20 &&
        metrics.strikethrough_size != metrics.strikethrough_size &&
        metrics.subscript_scale != metrics.subscript_scale;
    fvm_font_destroy(font);
    font = 0;
    memcpy(data, original, sizeof(data));
    if (!passed || !decorate(data) || fvm_font_read(data, sizeof(data), 0, 12, &font) != FVM_OK)
    {
        return 0;
    }
    memset(data, 0, sizeof(data));
    passed = fvm_font_fte_metrics(font, 20, &metrics) == FVM_OK &&
        metrics.strikethrough_offset == -5 && metrics.strikethrough_size == 1 &&
        metrics.subscript_offset == 3 && metrics.subscript_scale == 0.5 &&
        metrics.superscript_offset == -8 && metrics.superscript_scale == 0.6 &&
        metrics.line_gap == 2 &&
        fvm_font_fte_metrics(font, 40, &metrics) == FVM_OK &&
        metrics.em_y == -32 && metrics.strikethrough_offset == -10 &&
        metrics.subscript_offset == 6 && metrics.subscript_scale == 0.5 &&
        fvm_font_fte_metrics(font, 0, &metrics) == FVM_OK && metrics.em_size == 0 &&
        metrics.strikethrough_size == 0 && metrics.superscript_scale == 0.6 &&
        fvm_font_fte_metrics(font, -1, &metrics) == FVM_INVALID_ARGUMENT &&
        metrics.em_size == 0 &&
        fvm_font_fte_metrics(font, 4097, &metrics) == FVM_INVALID_ARGUMENT &&
        metrics.em_size == 0;
    fvm_font_destroy(font);
    return passed;
}
#endif


/* EN: Return nonzero on any failed profile or unchanged-result contract.
 * RU: Вернуть ненулевое значение при отказе проверки контракта профиля. */
int main(void)
{
    FVM_FTEFontMetrics metrics;
    metrics.em_size = 314;
    if (fvm_font_fte_metrics(0, 20, 0) != FVM_INVALID_ARGUMENT ||
        fvm_font_fte_metrics(0, -1, &metrics) != FVM_INVALID_ARGUMENT ||
        metrics.em_size != 314)
    {
        return 1;
    }
#ifdef FVM_HAS_FONTS
    if (fvm_font_fte_metrics(0, 20, &metrics) != FVM_INVALID_ARGUMENT || !measured())
    {
        fprintf(stderr, "FTE design metrics mismatch\n");
        return 1;
    }
#else
    if (fvm_font_fte_metrics(0, 20, &metrics) != FVM_UNSUPPORTED || metrics.em_size != 314)
    {
        return 1;
    }
#endif
    return 0;
}
