/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture authored glyph geometry and query it independently of later display edits.
 * RU: Снять авторские метрики глифов и читать их независимо от будущих изменений сцены.
 */
#ifndef FVM_AVM2_TEXT_SNAPSHOT_METRICS_HPP
#define FVM_AVM2_TEXT_SNAPSHOT_METRICS_HPP
#include "names.hpp"
#include "flashvm/path.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Add a rooted static text fragment starting at the snapshot's character offset.
 * RU: Добавить удерживаемый фрагмент статического текста с заданного смещения снимка. */
FVM_Result capture_text_metrics(FVM_Object &clip, FVM_Object &fragments, size_t offset);


/* [GC:] EN: Associate changed glyph fragments with their live static display instances.
 * Frozen geometry and text never keep those instances alive.
 * RU: Связать изменённые фрагменты с живыми экземплярами текста.
 * Сохранённые геометрия и текст не удерживают эти экземпляры. */
FVM_Result apply_snapshot_selection(FVM_Object &snapshot, size_t first, size_t last, bool selected,
                                    FVM_ExecutionWorkScope &work);


/* EN: Append selected glyph rectangles in the renderer's coordinates and return the RGB paint.
 * RU: Добавить прямоугольники выделенных глифов в координатах вывода и вернуть цвет RGB. */
FVM_Result snapshot_selection_path(FVM_Object &display_state, const FVM_Affine &world,
                                    FVM_Path *&out, double &rgb);


/* [GC:] EN: Read inclusive glyph run records or locate the nearest authored glyph rectangle.
 * RU: Прочитать включающий диапазон глифов или найти ближайший авторский прямоугольник. */
FVM_Result query_text_metrics(FVM_Object &snapshot, const FVM_Value &name, size_t count,
                             const FVM_Value *args, FVM_ExecutionWorkScope &, FVM_Value &out);
}
#endif
