/* Copyright (c) 2026 bhgv
 * EN: Shared graphics path decoding and retained drawing.
 * RU: Общее декодирование графического пути и сохраняемое рисование.
 */
#ifndef FLASHVM_GRAPHICS_PATH_H
#define FLASHVM_GRAPHICS_PATH_H
#include "flashvm/path.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* EN: GraphicsPathCommand selectors. / RU: Селекторы GraphicsPathCommand. */
#define FVM_GRAPHICS_PATH_NO_OP 0
#define FVM_GRAPHICS_PATH_MOVE_TO 1
#define FVM_GRAPHICS_PATH_LINE_TO 2
#define FVM_GRAPHICS_PATH_CURVE_TO 3
#define FVM_GRAPHICS_PATH_WIDE_MOVE_TO 4
#define FVM_GRAPHICS_PATH_WIDE_LINE_TO 5
#define FVM_GRAPHICS_PATH_CUBIC_CURVE_TO 6
#define FVM_GRAPHICS_PATH_MAX_COMMANDS 65535UL
#define FVM_GRAPHICS_PATH_MAX_COORDINATES (6UL * FVM_GRAPHICS_PATH_MAX_COMMANDS)
#define FVM_GRAPHICS_PATH_NONZERO 0
#define FVM_GRAPHICS_PATH_EVEN_ODD 1

/* EN: Decode exact command and coordinate arrays, SWF 10+ (cubic SWF 13+).
 * Wide commands consume four numbers, ignoring the first pair. NO_OP
 * consumes none. The initial pen supplies an implicit MOVE. Used coordinates
 * must be finite and bounded. On success out receives an owned path; all
 * errors preserve out and input arrays.
 * RU: Декодировать точные массивы команд и координат, SWF 10+ (кубические
 * SWF 13+). Wide-команды потребляют четыре числа, игнорируя первую пару.
 * NO_OP не берёт чисел. Начальное перо задаёт неявный MOVE. Используемые
 * координаты конечны и ограничены. При успехе out получает новый путь,
 * при ошибке out и входные массивы не изменяются. */
FVM_API FVM_Result fvm_graphics_path_build(const long *commands, size_t command_count,
                                            const double *coordinates, size_t coordinate_count,
                                            double pen_x, double pen_y, unsigned int swf_version,
                                            FVM_Path **out);

/* [GC:] EN: Copy a separate native path with the current clip's style and
 * requested winding. Publish cursor and active path only on success.
 * RU: Скопировать отдельный путь с текущими стилями клипа и правилом
 * заливки. Публиковать курсор и активный путь только при успехе. */
FVM_API FVM_Result fvm_graphics_clip_append_path(FVM_Context *context, FVM_Object *clip,
                                                  const FVM_Path *path, unsigned int winding);

/* [GC:] EN: Decode with the retained pen and publish transactionally.
 * RU: Декодировать с текущим пером и опубликовать транзакционно. */
FVM_API FVM_Result fvm_graphics_clip_draw_path(FVM_Context *context, FVM_Object *clip,
                                                const long *commands, size_t command_count,
                                                const double *coordinates, size_t coordinate_count,
                                                unsigned int winding, unsigned int swf_version);
/* EN: Validate a single path selector and its exact operand count; wide
 * commands ignore their first pair just as the stream decoder does.
 * RU: Проверить один селектор и точное число операндов; wide-команды
 * игнорируют первую пару так же, как декодер потока. */
FVM_API FVM_Result fvm_graphics_path_validate_command(long command,
    const double *coordinates, size_t coordinate_count, unsigned int swf_version);

/* [GC:] EN: Append one validated selector to a same-context Vector.<int>
 * and its operands to Vector.<Number>, with atomic logical publication.
 * The caller keeps the vectors rooted. Fixed/gated/capacity/work failures
 * leave both vector lengths and elements unchanged.
 * RU: Добавить один проверенный селектор в Vector.<int> того же контекста
 * и операнды в Vector.<Number>, с атомарной логической публикацией.
 * Вызывающий удерживает векторы корнями. Ошибки fixed/версии/лимитов/работы
 * сохраняют длины и значения обоих векторов. */
FVM_API FVM_Result fvm_graphics_path_vector_append(FVM_Context *context,
    FVM_Object *commands, FVM_Object *data, long command,
    const double *coordinates, size_t coordinate_count, unsigned int swf_version);

#ifdef __cplusplus
}
#endif
#endif
