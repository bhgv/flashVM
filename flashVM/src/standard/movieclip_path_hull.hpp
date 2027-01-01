/* Copyright (c) 2026 bhgv
 * EN: Owner-local paint bounds derived from private retained path commands.
 * RU: Границы краски у владельца, полученные из внутренних команд контура.
 */
#ifndef FVM_MOVIECLIP_PATH_HULL_HPP
#define FVM_MOVIECLIP_PATH_HULL_HPP
#include "flashvm/path.h"

namespace fvm_movieclip_path
{


/* EN: Conservative control-point rectangle and command validation state.
 * RU: Консервативный прямоугольник контрольных точек и состояние проверки команд. */
struct Hull
{
    FVM_PathBounds box; /* Bounds in local path coordinates. */
    bool populated;    /* At least one coordinate was admitted. */
    bool open;         /* Another segment may follow without a Move. */
    bool valid;        /* All admitted commands have valid structure and coordinates. */


    /* EN: Prepare an empty path envelope. / RU: Подготовить границы пустого пути. */
    Hull();


    /* EN: Extend the hull with a retained command, or mark the envelope unusable.
     * RU: Расширить границы командой контура или пометить границы непригодными. */
    void add(const FVM_PathCommand &command);
};


/* EN: Borrow the optional envelope while the private command table is held by its owner.
 * RU: Заимствовать необязательные границы, пока владелец удерживает таблицу команд. */
const Hull *retained_hull(const FVM_Object &commands);


/* EN: Borrow validated, untransformed scalars until the private table changes.
 * RU: Заимствовать проверенные локальные координаты до изменения внутренней таблицы. */
const FVM_Path *local_path(const FVM_Object &commands);


/* EN: Adopt a complete local path for commands on success, clearing the caller's
 * pointer. On refusal the caller still owns path. Neither operation invokes script.
 * RU: Забрать готовый локальный контур commands при успехе и обнулить указатель.
 * При отказе path остаётся у вызывающего. Скрипты не вызываются. */
void keep_local_path(FVM_Object &commands, FVM_Path *&path);


/* EN: Attach an optional derived envelope after publication of a native path.
 * Allocation failure leaves the command table usable through ordinary replay.
 * RU: Прикрепить производные границы после публикации нативного контура.
 * При нехватке памяти таблица команд остаётся пригодной для обычного пути. */
void keep_hull(FVM_Object &commands, const Hull &hull);


/* EN: Extend previously retained bounds after successfully appending command.
 * RU: Расширить прежние границы после успешного добавления команды. */
void extend_hull(FVM_Object &commands, const FVM_PathCommand &command);


/* EN: Restore the saved bounds after truncating an unsuccessful compound append.
 * RU: Восстановить сохранённые границы после отката составной команды. */
void restore_hull(FVM_Object &commands, const Hull &saved);
}
#endif
