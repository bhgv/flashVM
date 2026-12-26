/* FlashVM: internal bridge between MovieClip instances and SWF display-list controls. */
#ifndef FVM_MOVIECLIP_SCENE_HPP
#define FVM_MOVIECLIP_SCENE_HPP /* Include guard for scene-control dispatch. */
#include "../core/runtime.hpp"

class FVM_ExecutionWorkScope; /* Shared budget of a media tick. */
class FVM_NativeCallGuard;    /* Native barrier that may be suspended during AS3 calls. */


/* EN: Describe controls already applied before ENTER_FRAME in one forward frame.
 * RU: Описать команды очередного кадра, применённые до ENTER_FRAME. */
struct FVM_SceneRemovals
{
    unsigned long frame; /* Upcoming frame, or zero when no prefix was applied. */
    size_t count;         /* Leading removal controls already consumed. */
};


/* [GC:] Return validated private clip state owned by its managed resource edge. */
FVM_Result fvm_movieclip_scene_state(FVM_Object *, FVM_Object **);


/* [GC:] Return a same-context child table; errors preserve output.
 * Bounded legacy-slot migration shares native work and precharges copies before mutation. */
FVM_Result fvm_movieclip_scene_children(FVM_Object *, FVM_Object **);


/* Place a new symbol with its decoded pose before invoking its registered constructor. */
FVM_Result fvm_movieclip_scene_insert(FVM_Context *, FVM_Object *parent, FVM_Object *placement, FVM_Object **out);


/* Update only explicitly present placement fields on an existing instance. */
FVM_Result fvm_movieclip_scene_update(FVM_Context *, FVM_Object *, FVM_Object *placement);


/* Replace static vector resources in place without exchanging a MovieClip timeline. */
FVM_Result fvm_movieclip_scene_replace(FVM_Context *, FVM_Object *, FVM_Object *placement);


/* Read effective native detachment through the parent chain; errors preserve output. */
FVM_Result fvm_movieclip_scene_removed(FVM_Context *, FVM_Object *, bool *out);

/* EN: Read effective detachment of clip through native parent edges, excluding
 * root (walk to the top when root is null). A nonnull
 * root belongs to c and must be an ancestor or clip itself. Return a copied
 * flag only on success; NOT_FOUND when root is not an ancestor. A detached node below root is removed even if root
 * has itself been detached. No guest callbacks or ownership transfer;
 * owner thread; caller retains clip and root.
 * RU: Прочитать отсоединение clip по нативным предкам без проверки root
 * (при null — до вершины дерева). Ненулевой root принадлежит c и является
 * предком или самим clip. Записать флаг только при успехе; NOT_FOUND, если root не предок. Отсоединённый
 * узел ниже root считается снятым независимо от самого root. Без гостевых
 * callback и передачи владения; поток-владелец; clip и root удерживает вызывающий. */
FVM_Result fvm_movieclip_scene_removed_until(FVM_Context *c, FVM_Object *clip, FVM_Object *root, bool *out);



/* Force removal by the timeline, including authored depths, and stop the detached instance. */
FVM_Result fvm_movieclip_scene_remove(FVM_Context *, FVM_Object *);


/* [GC:] EN: Enter the fresh child on the owner's existing work budget, outside any AVM2 activation.
 * RU: Исполнить первый кадр потомка с бюджетом владельца вне активации AVM2. */
FVM_Result fvm_movieclip_scene_enter_loaded(FVM_Context *, FVM_Object *, FVM_ExecutionWorkScope &);


/* [GC:] EN: Construct clip's selected, unentered AS3 frame under the shared work
 * budget and barrier. Return the constructed frame in frame, or zero when idle.
 * RU: Построить выбранный, ещё не исполненный кадр AS3 с общим бюджетом и барьером.
 * Записать номер построенного кадра в frame или ноль, если перехода нет. */
FVM_Result fvm_movieclip_scene_apply_seek(FVM_Object &clip, FVM_ExecutionWorkScope &work,
                                         FVM_NativeCallGuard &guard, const FVM_SceneRemovals &removals,
                                         unsigned long &frame);


/* [GC:] EN: Unlink the leading explicit removals of clip's next incremental frame and
 * send lifecycle events. Return the consumed prefix using the shared work and barrier.
 * RU: Выполнить начальные явные удаления очередного кадра clip и разослать события.
 * Вернуть число выполненных команд с общим бюджетом и барьером. */
FVM_Result fvm_movieclip_scene_prepare_removals(FVM_Object &clip, FVM_ExecutionWorkScope &work,
                                               FVM_NativeCallGuard &guard, FVM_SceneRemovals &removals);


/* [GC:] EN: Snapshot authored children absent from the specified frame.
 * Caller roots children. Preserve programmatically placed clips and matching placements.
 * RU: Снять снимок авторских потомков, отсутствующих в указанном кадре.
 * Вызывающий удерживает children. Программные клипы и совпавшие размещения сохраняются. */
FVM_Result fvm_movieclip_scene_departing(FVM_Object &clip, unsigned long frame, FVM_ExecutionWorkScope &work,
                                         fvm_detail::vector<FVM_Value> &children);


/* [GC:] EN: Advance an entered clip to its selected natural destination before detachment.
 * Return the constructed frame under the shared work and native barrier.
 * RU: Продвинуть запущенный клип до выбранного обычного кадра до отсоединения.
 * Вернуть построенный кадр с общим бюджетом и нативным барьером. */
FVM_Result fvm_movieclip_scene_advance_departing(FVM_Object &clip, FVM_Object &data, unsigned long selected,
                                                 FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard,
                                                 unsigned long &frame);


/* EN: Apply frame to the retained clip in its owning context. A forward step
 * skips consumed control records. Jumps and loops reconstruct authored state.
 * RU: Применить frame к удерживаемому клипу его контекста. При шаге вперёд
 * пропустить consumed обработанных команд. Переходы и циклы восстанавливают состояние. */
FVM_Result fvm_movieclip_scene_run(FVM_Context *, FVM_Object *, unsigned long frame, bool loop, size_t consumed = 0);
#endif
