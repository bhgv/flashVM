/* Copyright (c) 2026 bhgv
 * EN: Internal display-list queries for a standard TextField.
 * RU: Внутренние запросы списка отображения для штатного TextField.
 */
#ifndef FVM_TEXT_DISPLAY_HPP
#define FVM_TEXT_DISPLAY_HPP
#include "flashvm/standard_text.h"
#include "text_html.hpp"

enum FVM_TextLineQuery
{
    FVM_TEXT_LINE_COUNT,      /* Number of visual lines. */
    FVM_TEXT_LINE_TEXT,       /* Original string covered by a visual line. */
    FVM_TEXT_LINE_OFFSET,     /* UTF-16 start offset of a visual line. */
    FVM_TEXT_LINE_LENGTH,     /* UTF-16 length including its delimiter. */
    FVM_TEXT_LINE_INDEX,      /* Visual line at a UTF-16 code unit. */
    FVM_TEXT_PARAGRAPH_START, /* First UTF-16 unit of a logical paragraph. */
    FVM_TEXT_PARAGRAPH_SIZE   /* Logical paragraph length including its delimiter. */
};


/* [GC:] EN: Read the field's current visual lines. A missing line returns NOT_FOUND.
 * RU: Прочитать текущие визуальные строки поля. Отсутствующая строка возвращает NOT_FOUND. */
FVM_Result fvm_textfield_line_query(FVM_Object &object, FVM_TextLineQuery query, long index, FVM_Value &out);


/* EN: Copy x, width, height, ascent, descent and leading in pixels. Invalid line indices return NOT_FOUND.
 * RU: Скопировать x, ширину, высоту, подъём, спуск и интерлиньяж в пикселях. Неверный индекс возвращает NOT_FOUND. */
FVM_Result fvm_textfield_line_metrics(FVM_Object &object, long index, double (&out)[6]);


/* EN: Find the visual line covering field-local pixels x/y. Write -1 for a miss.
 * RU: Найти визуальную строку в локальной точке x/y поля. При промахе записать -1. */
FVM_Result fvm_textfield_line_at(FVM_Object &object, double x, double y, FVM_Value &out);


/* EN: Snapshot of a shaped cell in field-local pixels.
 * RU: Снимок сформированной ячейки в локальных пикселях поля. */
struct FVM_TextCharacterBox
{
    double x;      /* Left edge including viewport offset. / Левая граница с прокруткой. */
    double y;      /* Top of the line body. / Верх области строки. */
    double width;  /* Combined cluster advance. / Суммарный шаг кластера. */
    double height; /* Ascent plus descent. / Подъём и спуск. */
};


/* [GC:] EN: Copy the cell at a UTF-16 index. Missing cells return NOT_FOUND.
 * RU: Скопировать ячейку по индексу UTF-16. При отсутствии вернуть NOT_FOUND. */
FVM_Result fvm_textfield_character_bounds(FVM_Object &object, long index, FVM_TextCharacterBox &out);


/* [GC:] EN: Resolve a visible cell to its first UTF-16 index, or -1 on a miss.
 * RU: Найти первый индекс UTF-16 видимой ячейки или вернуть -1 при промахе. */
FVM_Result fvm_textfield_character_at(FVM_Object &object, double x, double y, long &index);


/* [GC:] EN: Set markup through the ordinary field binding with AVM2 paragraph rules.
 * RU: Задать разметку обычной привязкой поля с правилами абзацев AVM2. */
FVM_Result fvm_textfield_set_avm2_markup(FVM_Object &object, const FVM_Value &value);


/* EN: Report whether the field lays out visible HTML images.
 * RU: Проверить, размещает ли поле видимые изображения HTML. */
bool fvm_textfield_wraps_markup(const FVM_Object &object);


/* EN: Image geometry at the field's current scroll position.
 * RU: Геометрия изображения при текущей прокрутке поля. */
struct FVM_TextFieldImageBox
{
    FVM_Object *object; /* Borrowed display object rooted by the current markup. */
    double x;           /* Field-local left edge after applying scroll. */
    double y;           /* Field-local top edge after applying scroll. */
    double width;       /* Laid-out width. */
    double height;      /* Laid-out height. */
};


/* [GC:] EN: Read current image boxes under the caller's rooted field and viewport.
 * RU: Прочитать прямоугольники изображений под корнем поля и в области просмотра. */
FVM_Result fvm_textfield_image_boxes(FVM_Object &object, const FVM_TextFieldScrollInfo &viewport,
                                    fvm_detail::vector<FVM_TextFieldImageBox> &boxes);


/* EN: Propose a Unicode scalar insertion point in field-local pixels, or -1 outside.
 * RU: Вернуть позицию вставки в локальных пикселях поля либо -1 за его пределами. */
FVM_Result fvm_textfield_scalar_at(FVM_Context *, FVM_Object *, double x, double y, long &index);


/* EN: Export detached preview paths and their two RGB colors. Empty previews return null paths.
 * RU: Выдать отдельные контуры предпросмотра и два цвета RGB. Пустой результат содержит null. */
FVM_Result fvm_textfield_preview_paths(FVM_Context *, FVM_Object *, FVM_Path **selection, FVM_Path **caret,
    double &selection_rgb, double &caret_rgb);


/* EN: Copy paintable contours for field in context on its owner thread. A
 * nonnull ranges array selects count source byte spans. On success out owns
 * a detached path and partially visible contours keep their original shape.
 * RU: Скопировать видимые контуры field в потоке владельца context. Ненулевой
 * ranges задаёт count диапазонов байтов. При успехе out владеет отдельным
 * контуром. Частично видимые контуры сохраняют форму. */
FVM_Result fvm_textfield_visible_path(FVM_Context *, FVM_Object *, const FVM_TextPathRange *ranges,
    size_t count, FVM_Path **out, fvm_detail::vector<size_t> *row_ends = 0);


/* EN: Copy the visible glyphs for count HTML ranges, including their chosen
 * underline style or the field's underline. The owner receives an owned path.
 * RU: Скопировать видимые глифы count диапазонов HTML с их подчёркиванием
 * или общим подчёркиванием поля. Поток владельца получает отдельный контур. */
FVM_Result fvm_textfield_html_visible_path(FVM_Context *, FVM_Object *, const FVM_TextPathRange *ranges,
    size_t count, FVM_TextRangeUnderline underline, FVM_Path **out, fvm_detail::vector<size_t> *row_ends = 0);
#if defined(FVM_HAS_FONTS) && defined(FVM_HAS_AGG) && defined(RENDER_JOBS)
struct FVM_MovieRaster;

/* EN: Schedule newly exposed halo pages without changing the displayed viewport.
 * RU: Запланировать новые соседние страницы без изменения видимой области. */
void fvm_textfield_prepare_halo(FVM_Context &, FVM_Object &, const FVM_Affine &,
    const FVM_TextFieldScrollInfo &, const FVM_MovieRaster &, double rgb);
#endif
#endif
