/* FlashVM: explicit primary-pointer notifications for desktop, stylus and touch hosts. */
#ifndef FLASHVM_MOUSE_H
#define FLASHVM_MOUSE_H                     /* Guard the public C89 Mouse listener ABI. */
#include "flashvm.h"
#define FVM_MOUSE_CURSOR_MIN_SWF_VERSION 5U /* First supported Mouse.hide/show script version. */
#define FVM_MOUSE_MIN_SWF_VERSION 6U        /* First supported Mouse listener namespace. */
#define FVM_MOUSE_MAX_LISTENERS 1024U       /* Maximum unique registered objects per context. */
#ifdef __cplusplus
extern "C"
{
#endif
/* Each event is explicit: a touch host maps its chosen primary contact to down/move/up. */
typedef enum FVM_MouseEventType
{
    FVM_MOUSE_EVENT_MOVE = 1, /* Pointer moved, with or without a held primary button. */
    FVM_MOUSE_EVENT_DOWN = 2, /* Primary button/contact began. */
    FVM_MOUSE_EVENT_UP = 3    /* Primary button/contact ended. */
} FVM_MouseEventType;

/* Registration and dispatch share the context work budget with nested AVM1.
 * Exhaustion/cancellation returns FVM_ERROR; preparation preserves published state,
 * while delivery failure preserves new input and completed callbacks. */


/* [GC:] Retain a same-context listener once; duplicate registration succeeds unchanged. */
FVM_API FVM_Result fvm_input_add_mouse_listener(FVM_Context *, FVM_Object *listener);


/* Remove by identity; require removed, set it to 0/1 on success and preserve it on error. */
FVM_API FVM_Result fvm_input_remove_mouse_listener(FVM_Context *, FVM_Object *listener,
                                                   int *removed);


/* Deliver one event synchronously on the VM owner thread, using finite world/stage pixels.
 * Snapshot OOM preserves position; after publication drag/handler errors keep position.
 * Nested Mouse dispatch is rejected. Listener edits affect later events; no device is opened. */
FVM_API FVM_Result fvm_input_dispatch_mouse(FVM_Context *, FVM_MouseEventType,
                                            double world_x, double world_y);


/* Deliver a finite signed wheel delta in host-normalized scroll lines (+up, -down),
 * at finite world coordinates. All finite deltas, including zero, are explicit events.
 * Publish position/update drag, then call onMouseWheel(delta) on rooted Mouse listeners.
 * Same lifecycle, snapshot/OOM, error and cross-event recursion rules as pointer dispatch.
 * No hit-test target is supplied, no focus/scroll action or OS wheel scaling is inferred. */
FVM_API FVM_Result fvm_input_dispatch_mouse_wheel(FVM_Context *, double delta,
                                                  double world_x, double world_y);


/* [GC:] EN: Deliver a secondary click to the AVM2 hit target in stage pixels.
 * The borrowed context stays on its owner thread. Primary press, focus and drag are untouched.
 * RU: Доставить правый щелчок цели AVM2 в координатах сцены.
 * Контекст остаётся у владельца. Основное нажатие, фокус и перетаскивание не меняются. */
FVM_API FVM_Result fvm_input_dispatch_secondary_click(FVM_Context *, double stage_x, double stage_y);

/* EN: Middle button press/release does not change primary focus or press state.
 * RU: Средняя кнопка не меняет фокус или состояние основной. */
FVM_API FVM_Result fvm_input_dispatch_middle_pointer(FVM_Context *, FVM_MouseEventType, double stage_x, double stage_y);


/* EN: Cancel the AVM2 primary press on the owner thread and deliver Event.CANCEL to Stage.
 * The borrowed context stays owned by the caller. No click or mouseUp is generated.
 * A context without an active AVM2 Stage has no press to cancel.
 * RU: Отменить нажатие AVM2 в потоке владельца и доставить Event.CANCEL в Stage.
 * Контекст остаётся у вызывающего. События click и mouseUp не создаются. */
FVM_API FVM_Result fvm_input_cancel_primary_pointer(FVM_Context *);


/* Read the context's requested cursor visibility (initially 1). Require non-null output.
 * Owner-thread only, outside GC/release/teardown. Invalid calls preserve output.
 * No allocation, script, device query or guarantee that a physical cursor exists. */
FVM_API FVM_Result fvm_input_get_cursor_visible(FVM_Context *, int *visible);


/* Request visible=0/1 and return the previous request through mandatory previous output.
 * Invalid arguments preserve state/output; no allocation/callback/OS operation occurs.
 * A host applies the queried request to its own window on its native owner thread.
 * Position, button, focus, listener registrations and pending input remain unchanged. */
FVM_API FVM_Result fvm_input_set_cursor_visible(FVM_Context *, int visible, int *previous);


/* EN: Standard pointer shape request; AUTO leaves selection to the presenter.
 * RU: Запрос стандартной формы; AUTO оставляет выбор отображающему адаптеру. */
typedef enum FVM_CursorKind
{
    FVM_CURSOR_AUTO = 0,
    FVM_CURSOR_ARROW = 1,
    FVM_CURSOR_BUTTON = 2,
    FVM_CURSOR_HAND = 3,
    FVM_CURSOR_IBEAM = 4,
    FVM_CURSOR_CUSTOM = 5 /* Registered name / Зарегистрированное имя: cursor_image.h. */
} FVM_CursorKind;


/* EN: Logical request and host-declared persistent pointer, not OS handles.
 * Initialize struct_size to sizeof(FVM_CursorState).
 * RU: Логический запрос и декларация хоста, без дескрипторов ОС.
 * Заполнить struct_size = sizeof(FVM_CursorState). */
typedef struct FVM_CursorState
{
    size_t struct_size;
    FVM_CursorKind kind;
    int visible;
    int persistent;
} FVM_CursorState;


/* EN: Owner-thread query. Invalid calls leave the whole output unchanged.
 * RU: Запрос потока владельца. При ошибке снимок целиком сохранён. */
FVM_API FVM_Result fvm_input_get_cursor_state(FVM_Context *, FVM_CursorState *);


/* EN: Resolve the current request at finite stage coordinates for presentation.
 * Explicit standard/custom kinds pass through. AUTO consults the active AVM2
 * Stage and returns ARROW, HAND or IBEAM; without an existing Stage, returns AUTO.
 * Owner thread; bounded scene traversal may allocate. No pointer event, request
 * or coordinate change. Invalid inputs and traversal errors preserve *out.
 * RU: Разрешить текущий запрос в конечных координатах сцены для вывода.
 * Явные формы проходят без изменений; AUTO выбирает ARROW, HAND или IBEAM
 * на активной AVM2 Stage; без существующей Stage возвращает AUTO.
 * Поток владельца; ограниченный обход может выделять память. Без события
 * мыши, изменения запроса или координат. При ошибке *out сохраняется. */
FVM_API FVM_Result fvm_input_resolve_cursor(FVM_Context *context, double stage_x, double stage_y,
                                             FVM_CursorKind *out);


/* EN: Set a standard kind without changing visibility, position or capabilities.
 * RU: Задать стандартную форму, не меняя видимость, позицию и возможности. */
FVM_API FVM_Result fvm_input_set_cursor_kind(FVM_Context *, FVM_CursorKind);


/* EN: Host declaration of persistent cursor support, initially false.
 * Valid 0/1 only; does not control cursor visibility or pointer events.
 * RU: Декларация хостом постоянного указателя; по умолчанию false.
 * Только 0/1; не влияет на видимость и события указателя. */
FVM_API FVM_Result fvm_input_set_cursor_persistent(FVM_Context *, int);


/* Atomically install Mouse.hide/show for SWF5--8 and the SWF6--8 listener subset after standard
 * objects. Listener members are present but return UNSUPPORTED in SWF5, including preinstalled
 * namespaces. Conflicts are preserved. No physical cursor is owned; does not install Key/Selection. */
FVM_API FVM_Result fvm_standard_mouse_install(FVM_Context *);
#ifdef __cplusplus
}
#endif
#endif
