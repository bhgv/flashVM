/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep AS3 frame broadcasts and frame scripts ordered across a tick.
 * RU: Упорядочивать кадровые события и скрипты AS3 в пределах одного тика.
 */
#ifndef FVM_AVM2_FRAME_PHASES_HPP
#define FVM_AVM2_FRAME_PHASES_HPP
#include "frame_construction.hpp"
#include "loader_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"

class FVM_NativeCallGuard; /* Native barrier that the tick may open after rooting. */

namespace fvm_avm2
{


/* [GC:] EN: Stage frame callbacks until projection finishes for all tick roots.
 * RU: Отложить кадровые скрипты до окончания проекции всех корней тика. */
class FramePhases
{
  public:


    /* EN: Pass the active AS3 call allowance to native frame control.
     * RU: Передать бюджет вызова AS3 нативной навигации. */
    class SeekCaller
    {
        FramePhases *phases_; /* Borrowed coordinator for this tick. */
        const SeekCaller *previous_; /* Restored after synchronous reentry. */

        SeekCaller(const SeekCaller &);
        SeekCaller &operator=(const SeekCaller &);

      public:
        const size_t available; /* Allocation allowance of the active AS3 frame. */
        const unsigned int depth; /* Depth of the nested lifecycle delivery. */


        /* EN: Borrow the context and capture the remaining allowance and next depth.
         * RU: Заимствовать контекст и запомнить остаток бюджета и глубину следующего вызова. */
        SeekCaller(FVM_Context &context, size_t allowance, unsigned int next_depth);


        /* EN: Restore the previous navigation caller on every exit.
         * RU: Восстановить предыдущего вызывающего при любом выходе. */
        ~SeekCaller();
    };

  private:


    /* [GC:] EN: One callback candidate captured when its timeline is projected.
     * RU: Кандидат на исполнение скрипта, сохранённый при проекции шкалы. */
    struct Frame
    {
        FVM_Object *clip; /* Captured receiver, rooted in retained_. */
        FVM_Object *data; /* State supplying this script, rooted in retained_. */
        unsigned long frame; /* Absolute frame constructed for this invocation. */
        bool departing;      /* A natural wrap allowed one script after detachment. */
    };


    /* [GC:] EN: Track the clip and state of one freshly constructed authored symbol.
     * RU: Сохранить клип и состояние только что созданного авторского символа. */
    struct NewChild
    {
        FVM_Object *clip; /* Captured receiver, rooted in retained_. */
        FVM_Object *data; /* State supplying its initial frame, rooted in retained_. */
    };


    /* [GC:] EN: Tie an already-applied prefix to the state it changed.
     * RU: Связать обработанные удаления с изменённым состоянием. */
    struct Removals
    {
        FVM_Object *data;         /* State retained in retained_. */
        FVM_SceneRemovals result; /* Consumed controls and their frame. */
    };

    FVM_Context *context_; /* Owner, or null when no AVM2 domain is live. */
    FramePhases *previous_; /* Earlier coordinator restored when this scope ends. */
    FVM_ExecutionWorkScope &work_; /* Shared budget for traversal and calls. */
    FVM_NativeCallGuard &guard_; /* Native barrier of the tick. */
    FrameConstruction construction_; /* Ordinary native projections awaiting ActionScript construction. */
    const SeekCaller *seek_caller_; /* Active nested AS3 navigation parameters, or null from the host. */
    bool recording_seeks_; /* Accept explicit navigation during frame events and main construction. */
    bool recording_late_children_; /* Capture authored placements during a late projection. */
    bool replay_late_children_; /* Record nested SWF 9 callback registration during late projection. */
    bool dispatching_enter_; /* ENTER_FRAME listeners may read the selected playhead. */
    bool dispatching_constructed_; /* FrameConstructed broadcast is in progress. */
    FVM_Object *script_clip_; /* Receiver of the currently running frame script, retained in pending_. */
    unsigned long script_seek_; /* Last deferred self-navigation, or zero. */
    bool script_play_; /* Play flag for the deferred self-navigation. */
    size_t next_script_; /* Index of the first frame script candidate not yet visited. */
    fvm_detail::map<size_t, Frame> selected_frames_; /* [GC:] Natural playhead selections for this tick. */
    fvm_detail::vector<Frame> pending_; /* Frame scripts in native construction order. */
    fvm_detail::vector<Frame> cleanup_; /* [GC:] Scripts registered during a late SWF 9 placement. */
    fvm_detail::map<size_t, FVM_Object *> held_frames_; /* [GC:] Timeline states held for this tick. */
    fvm_detail::map<size_t, Frame> early_frames_; /* Seek projections deferred to traversal order for scripting. */
    fvm_detail::map<size_t, Removals> early_removals_; /* Explicit removals already applied before ENTER_FRAME. */
    fvm_detail::vector<FVM_Value> seeks_; /* [GC:] Requested navigation in listener order. */
    fvm_detail::vector<NewChild> late_children_; /* [GC:] New authored clips, rooted in retained_. */
    fvm_detail::map<size_t, FVM_Object *> late_script_states_; /* [GC:] States whose constructors can queue cleanup. */
    fvm_detail::vector<FVM_Value> retained_; /* [GC:] Receivers and states from pending_. */
    FVM_ValueVectorRootScope roots_; /* [GC:] Retain the queue across callbacks. */
    FVM_ValueVectorRootScope seek_roots_; /* [GC:] Retain receivers until their navigation is processed. */

    FramePhases(const FramePhases &);
    FramePhases &operator=(const FramePhases &);


    /* [GC:] EN: Select clip playheads and apply early removals on the retained subtree.
     * RU: Выбрать кадры клипов и выполнить ранние удаления в удерживаемом поддереве. */
    FVM_Result prepare_removals(const fvm_detail::vector<FVM_Value> &nodes);


    /* [GC:] EN: Project selected native frames before listeners read the display list.
     * RU: Спроецировать выбранные нативные кадры до чтения списка слушателями. */
    FVM_Result prepare_placements(const fvm_detail::vector<FVM_Value> &nodes);


    /* [GC:] EN: Finish the selected ticks of authored children dropped by a natural wrap.
     * RU: Завершить выбранные тики авторских потомков, исчезающих при возврате на первый кадр. */
    FVM_Result prepare_wrap(FVM_Object &clip);


    /* [GC:] EN: Remember a projection already performed before ordinary traversal.
     * RU: Запомнить построение, уже выполненное до обычного обхода. */
    void remember_early_frame(FVM_Object &clip, FVM_Object &data, unsigned long frame);


    /* [GC:] EN: Select the automatic destination before ENTER_FRAME if this clip already entered.
     * RU: Выбрать автоматический кадр перед ENTER_FRAME для уже запущенного клипа. */
    FVM_Result select_frame(FVM_Object &clip, FVM_Object &data);


    /* [GC:] EN: Snapshot and notify the rooted receivers of id. A canonical tick
     * also delivers to Stage and live receivers outside the display tree.
     * RU: Зафиксировать получателей id и доставить событие. Тик основного фильма
     * охватывает также Stage и живых получателей вне дерева сцены. */
    FVM_Result event(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels, LoaderEvent id);


    /* [GC:] EN: Construct queued seeks and retain completed frames until their scripts run.
     * Early projections keep scripts in the regular traversal order.
     * RU: Построить кадры отложенных переходов и удерживать их до вызова скриптов.
     * Ранние переходы сохраняют порядок скриптов обычного обхода. */
    FVM_Result apply_seeks(bool early);


    /* [GC:] EN: Finish navigation requested before the constructed broadcast.
     * Restore display traversal order when such navigation adds scripts.
     * RU: Завершить переходы до рассылки FrameConstructed и восстановить
     * порядок обхода сцены, если они добавили скрипты. */
    FVM_Result construct_pending(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels);


    /* [GC:] EN: Consume the pending hold after inheriting the parent's hold for this tick.
     * RU: Снять ожидающее удержание после наследования удержания родителя на этот тик. */
    bool consume_frame_hold(FVM_Object &clip, FVM_Object &data);


    /* EN: Check for a still-pending constructed-phase hold.
     * RU: Проверить ожидающее удержание после frameConstructed. */
    bool pending_frame_hold(FVM_Object &data) const;


    /* [GC:] EN: Enter each still-staged authored child captured during a late seek.
     * Reuse the tick budget; children created while entering are appended to the queue.
     * RU: Войти в кадры новых авторских потомков, оставшихся на сцене после перехода.
     * Использовать бюджет тика, добавляя новых потомков в очередь по мере их появления. */
    FVM_Result enter_late_children();


    /* [GC:] EN: Run the queued scripts for clips still on the constructed frame.
     * RU: Выполнить скрипты клипов, оставшихся на построенном кадре. */
    FVM_Result run_scripts();

  public:


    /* [GC:] EN: Borrow the optional owner, budget and barrier for one tick.
     * RU: Заимствовать необязательный контекст, бюджет и барьер на один тик. */
    FramePhases(FVM_Context *context, FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard);


    /* EN: Restore the earlier coordinator on normal return and error paths.
     * RU: Восстановить прежний координатор при обычном возврате и ошибке. */
    ~FramePhases();


    /* [GC:] EN: Retain clip if an owner-thread frame listener is selecting its frame.
     * RU: Удержать clip, если слушатель кадра в потоке владельца выбирает его кадр. */
    static void request_seek(FVM_Context &context, FVM_Object &clip);


    /* EN: Check whether this owner's current tick is broadcasting FrameConstructed.
     * RU: Проверить, рассылает ли текущий тик владельца событие FrameConstructed. */
    static bool dispatching_constructed(const FVM_Context &context);


    /* [GC:] EN: Mark one tick of playhead hold after a SWF 9 constructed-phase seek.
     * RU: Удержать шкалу на один тик после перехода SWF 9 из frameConstructed. */
    static void hold_constructed_seek(FVM_Context &context, FVM_Object &clip, FVM_Object &data);


    /* [GC:] EN: Hold a newly constructed explicit placement on its first frame for the next tick.
     * RU: Удержать построенное явным переходом размещение на первом кадре в следующем тике. */
    static void hold_seek_placement(FVM_Object &clip);


    /* [GC:] EN: Queue a current-frame callback registered by a late authored child.
     * RU: Добавить скрипт текущего кадра, зарегистрированный поздним авторским потомком. */
    static void record_late_script(FVM_Context &context, FVM_Object &clip, FVM_Object &data, unsigned long frame);


    /* EN: Check whether this timeline must keep its playhead on the current tick.
     * RU: Проверить, требуется ли сохранить положение шкалы на текущем тике. */
    bool frame_held(const FVM_Object &clip, const FVM_Object &data) const;


    /* EN: For this state, return the retained selection. A selected zero stays stopped.
     * RU: Вернуть запомненный выбор для этого состояния. Выбор нуля оставляет клип остановленным. */
    bool selected_frame(const FVM_Object &clip, const FVM_Object &data, unsigned long &out) const;


    /* EN: During ENTER_FRAME return the selected absolute frame, or zero for the stored playhead.
     * RU: Во время ENTER_FRAME вернуть выбранный абсолютный кадр или ноль для сохранённого положения. */
    static unsigned long visible_frame(const FVM_Object &clip, const FVM_Object &data);


    /* EN: Resolve an AS3 child reference while ENTER_FRAME can see native placeholders.
     * RU: Разрешить ссылку AS3, пока ENTER_FRAME видит позиции будущих потомков. */
    static FVM_Object *visible_child(FVM_Object *child);


    /* [GC:] EN: Publish native slots of an explicit seek during ENTER_FRAME. Keep constructors queued.
     * RU: Показать нативные позиции явного перехода из ENTER_FRAME. Конструкторы оставить в очереди. */
    static FVM_Result project_enter_seek(FVM_Context &context, FVM_Object &clip, FVM_Object &data,
                                         unsigned long frame, bool play);


    /* EN: Borrow the owner's construction queue for the current tick, or null outside it.
     * RU: Получить очередь построения текущего тика владельца, либо ноль вне тика. */
    static FrameConstruction *construction(FVM_Context &context);


    /* [GC:] EN: Retain a freshly projected authored clip and its data during late navigation.
     * The owner thread calls this before running the constructor of clip.
     * RU: Удержать новый авторский клип и его состояние data при позднем переходе.
     * Поток владельца вызывает этот метод до конструктора clip. */
    static void record_late_child(FVM_Context &context, FVM_Object &clip, FVM_Object &data);


    /* [GC:] EN: Defer a frame script's self-navigation. A zero frame cancels
     * a previous request while allowing the caller to update play mode now.
     * RU: Отложить переход кадрового скрипта в своём клипе. Нулевой кадр
     * отменяет предыдущий запрос, чтобы вызывающий сразу сменил режим. */
    static bool queue_script_seek(FVM_Context &context, FVM_Object &clip, unsigned long frame, bool play);


    /* EN: Return the early projection for the current state of clip, or zero.
     * RU: Вернуть номер ранней проекции текущего состояния clip или ноль. */
    unsigned long early_frame(FVM_Object &clip, FVM_Object &data) const;


    /* EN: Return any removal prefix previously applied to data for clip.
     * RU: Вернуть уже обработанные удаления для состояния data клипа clip. */
    FVM_SceneRemovals early_removals(FVM_Object &clip, FVM_Object &data) const;


    /* [GC:] EN: Retain the constructed frame's receiver and state for later delivery.
     * RU: Удержать получателя и состояние построенного кадра до исполнения. */
    void schedule(FVM_Object &clip, FVM_Object &data, unsigned long frame, bool departing = false);


    /* [GC:] EN: Deliver ENTER_FRAME, then construct its seeks before normal projection.
     * RU: Доставить ENTER_FRAME и построить кадры переходов до обычной проекции. */
    FVM_Result begin(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels);


    /* [GC:] EN: Deliver FRAME_CONSTRUCTED, scripts, late seeks and EXIT_FRAME.
     * RU: Доставить FRAME_CONSTRUCTED, выполнить скрипты, поздние переходы и послать EXIT_FRAME. */
    FVM_Result finish(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels);
};
}
#endif
