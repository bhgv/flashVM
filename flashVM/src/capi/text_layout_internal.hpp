/* Copyright (c) 2026 bhgv
 * EN: Borrow glyph outlines from an immutable layout for display composition.
 * RU: Заимствовать контуры глифов неизменяемой раскладки для отрисовки.
 */
#ifndef FVM_TEXT_LAYOUT_INTERNAL_HPP
#define FVM_TEXT_LAYOUT_INTERNAL_HPP /* Private shaped-layout operations. */

#include "flashvm/text_layout.h"
#include "text_layout_tab_alignment.h"
#include "../details/vector.hpp"


/* EN: Recognize a mandatory line separator already decoded from UTF-8.
 * RU: Распознать обязательный разделитель строк после декодирования UTF-8. */
inline bool fvm_text_layout_separator(unsigned long codepoint)
{
    return codepoint == 10 || codepoint == 13 || codepoint == 11 || codepoint == 12 ||
        codepoint == 0x85 || codepoint == 0x2028 || codepoint == 0x2029;
}


/* EN: Append glyph index from layout to path with added field-local shift x/y.
 * If clip is supplied, omit glyphs entirely outside its bounds. The caller
 * supplies a detached writable path. No script runs and no borrow escapes.
 * RU: Добавить глиф index раскладки layout в path со сдвигом x/y поля.
 * При наличии clip пропустить глифы целиком вне его рамки. Вызывающий
 * владеет отдельным доступным на запись контуром. Скрипт не выполняется. */
FVM_Result fvm_text_layout_append_glyph(const FVM_TextLayout *layout, size_t index, double x, double y,
    const FVM_PathBounds *clip, FVM_Path *path);


/* EN: On the layout owner, retain immutable geometry for a native worker.
 * A successful retain has a matching destroy call on either thread.
 * RU: Удержать неизменяемую геометрию в потоке владельца для нативной задачи.
 * Успешный захват требует парного вызова destroy из любого потока. */
bool fvm_text_layout_retain_for_render(FVM_TextLayout &layout);


/* EN: Contiguous owner-local paint candidates. The end indices are exclusive.
 * RU: Непрерывный диапазон кандидатов на отрисовку, правые границы не включены. */
struct FVM_TextLayoutVisibleRange
{
    size_t first_line, end_line;   /* Lines that may intersect the vertical clip. */
    size_t first_glyph, end_glyph; /* The corresponding range in painter order. */
};


/* EN: Find candidate rows for a layout-local band, allowing for actual ink
 * overhang and optional decoration offsets from the baseline.
 * RU: Найти строки для полосы в координатах раскладки с учётом выступов
 * контура глифа и смещений оформления от базовой линии. */
FVM_TextLayoutVisibleRange fvm_text_layout_visible_range(const FVM_TextLayout &layout, double top,
    double bottom, double decoration_top, double decoration_bottom);


/* EN: Vertical font metrics retained in the layout for one line.
 * RU: Вертикальные метрики шрифта одной строки, сохранённые в раскладке. */
struct FVM_TextLayoutLineBox
{
    double ascent;  /* Pixels above the baseline. */
    double descent; /* Pixels below the baseline. */
    double leading; /* Spacing between lines in pixels. */
    double unjustified_advance; /* Width before expansion / Ширина до растяжения. */
};


/* EN: Copy line index metrics from an immutable layout into out.
 * RU: Скопировать в out метрики строки index из неизменяемой раскладки. */
FVM_Result fvm_text_layout_line_box(const FVM_TextLayout *layout, size_t index, FVM_TextLayoutLineBox &out);


/* EN: Font and metrics for a contiguous logical span.
 * RU: Шрифт и метрики непрерывного логического диапазона. */
struct FVM_TextLayoutFaceSpan
{
    size_t last;             /* Exclusive UTF-8 byte limit. The preceding span supplies the start. */
    FVM_Font *font;          /* Borrowed only until layout creation returns. */
    FVM_FontMetrics metrics; /* Metrics at the resolved face size, in pixels. */
};


/* EN: A float at a logical byte position with measured size and a computed box.
 * RU: Плавающий объект в позиции байта с размером и вычисленным прямоугольником. */
struct FVM_TextLayoutImage
{
    size_t byte;  /* Source offset of the image marker. */
    double width; /* Content width in field-local pixels. */
    double height; /* Content height in field-local pixels. */
    double hspace; /* Clearance to the left and right. */
    double vspace; /* Clearance above and below. */
    bool right;   /* Align to the right margin. */
    double x;     /* Laid-out content origin, excluding the field gutter. */
    double y;     /* Laid-out content origin, before applying scroll. */
};


/* EN: Borrow the immutable placed image boxes until layout is destroyed.
 * RU: Заимствовать прямоугольники изображений до уничтожения layout. */
const fvm_detail::vector<FVM_TextLayoutImage> &fvm_text_layout_images(const FVM_TextLayout &layout);


/* EN: Lay out size UTF-8 bytes using count borrowed spans in logical order.
 * Options, shaping flags, tracking, indent, stops, stop count and periodic
 * tab behavior match the single-font layout. justify_block makes JUSTIFY
 * expand all nonfinal block lines, even before an explicit separator.
 * Leading separates variable
 * line heights. On success out owns glyphs and retains no spans or fonts.
 * RU: Разложить size байтов UTF-8 по count заимствованным диапазонам в
 * логическом порядке. Options, flags, интервалы, отступ и табуляция
 * имеют смысл обычной раскладки. justify_block растягивает все непоследние
 * строки JUSTIFY, даже перед явным разделителем. Leading разделяет строки разной высоты.
 * При успехе out владеет глифами без ссылок на диапазоны и шрифты. */
FVM_Result fvm_text_layout_create_spans(const FVM_TextLayoutFaceSpan *spans, size_t count, const char *text,
    size_t size, const FVM_TextLayoutOptions *options, unsigned int flags, double spacing, double leading,
    double indent, const double *stops, size_t stop_count, double period, FVM_TextLayout **out,
    const fvm_detail::vector<FVM_TextLayoutImage> *images = 0,
    const FVM_TextTabAlignment *alignments = 0, bool justify_block = false);


/* EN: Create single-face layout with explicit START stops followed by a
 * repeating period. Borrow font, text, options, flags and sorted count stops
 * until return; justify_block distinguishes the final block line from the
 * last line before a hard separator. out owns the result and is null on failure.
 * RU: Создать одношрифтовую раскладку с явными START-позициями и последующим
 * периодом. Заимствовать шрифт, текст, настройки, флаги и count отсортированных
 * позиций до возврата; justify_block различает конец блока и строку перед
 * обязательным разрывом. out владеет результатом, null при ошибке. */
FVM_Result fvm_text_layout_create_grid(FVM_Font *font, const char *text, size_t size,
    const FVM_TextLayoutOptions *options, unsigned int flags, const double *stops,
    size_t count, double period, FVM_TextLayout **out, const FVM_TextTabAlignment *alignments = 0, bool justify_block = false);

/* EN: Compose one line at a UTF-8 scalar/grapheme boundary in complete source.
 * Resolve bidi and scripts for its entire hard paragraph; choose a fresh
 * width for this line without recomposing prior widths or shaping later lines.
 * byte_start must be below size and must not split CRLF. Clusters and byte
 * ranges remain absolute in text. Ownership and tab/justify behavior match grid.
 * RU: Скомпоновать одну строку на границе скаляра/графемы полного UTF-8.
 * Разрешить bidi и письменность во всём текущем абзаце; выбрать новую
 * ширину строки без пересчёта прежних ширин и шейпинга последующих строк.
 * byte_start меньше size, не внутри CRLF. Кластеры и байты абсолютны в text.
 * Владение, табуляция и выравнивание как у grid. */
FVM_Result fvm_text_layout_create_grid_line(FVM_Font *font, const char *text, size_t size,
    size_t byte_start, const FVM_TextLayoutOptions *options, unsigned int flags,
    const double *stops, size_t count, double period, FVM_TextLayout **out,
    const FVM_TextTabAlignment *alignments = 0, bool justify_block = false);

/* EN: One original-source line with exact face spans over the entire text.
 * Resolve all scalar levels in its hard paragraph, but shape only the line
 * at byte_start. Span ends and returned clusters are absolute. No images;
 * caller owns the returned layout, and retains no fonts through it.
 * RU: Одна строка исходного текста с точными шрифтами всего диапазона.
 * Разрешить уровни всего текущего абзаца, формируя только строку byte_start.
 * Концы участков и кластеры абсолютны. Без изображений; раскладка принадлежит
 * вызывающему и не удерживает шрифты. */
FVM_Result fvm_text_layout_create_spans_line(const FVM_TextLayoutFaceSpan *spans, size_t span_count,
    const char *text, size_t size, size_t byte_start, const FVM_TextLayoutOptions *options,
    unsigned int flags, double leading, const double *stops, size_t count, double period,
    FVM_TextLayout **out, const FVM_TextTabAlignment *alignments = 0, bool justify_block = false);

#endif
