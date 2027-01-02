/* Copyright (c) 2026 bhgv
 * EN: Explicit DisVM input grant, worker FIFO and movie-owner state.
 * RU: Явно выданный ввод DisVM, FIFO worker и состояние владельца фильма.
 */
#ifndef FVM_PLAYER_INPUT_H
#define FVM_PLAYER_INPUT_H
#include "flashvm/styxrpc_playback.h"
#include "flashvm/keyboard.h"
#include "styxrpc/input_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PAIRED_INPUT_QUEUE 64U /* Ordered complete records, no dropping. */
#define FVM_PAIRED_INPUT_TURN 8U /* Maximum event callbacks per owner poll. */

#define FVM_PAIRED_KEYBOARD 1U /* Keys and committed text. */
#define FVM_PAIRED_MOUSE 2U /* Pointer, wheel and key pointer snapshots. */
#define FVM_PAIRED_TOUCH 4U /* Raw and emulated contacts. */

typedef struct FVM_PairedInputWorker FVM_PairedInputWorker; /* Owned reader thread. */


/* EN: One route for the keyboard, mouse and touch group.
 * RU: Единый маршрут для группы клавиатура, мышь и касания. */
typedef enum FVM_PairedInputRoute
{
    FVM_PAIRED_ROUTE_DEFAULT, /* Legacy --input selects DisVM; otherwise FlashVM. */
    FVM_PAIRED_ROUTE_FLASHVM, /* Native player/terminal input. */
    FVM_PAIRED_ROUTE_DISVM    /* Explicit authorized DVI1 files. */
} FVM_PairedInputRoute;


/* EN: Borrowed paths and contact declaration for the entire session.
 * RU: Пути и число контактов заимствованы на время сеанса. */
typedef struct FVM_PairedInputSource
{
    const char *data; /* Authorized relative VFS stream path. */
    const char *control; /* Distinct authorized metadata path. */
    unsigned contacts; /* Exact declared concurrent touch count. */
    FVM_PairedInputRoute initial_route; /* Launch selection, zero for implicit default. */
    unsigned kinds; /* Enabled DisVM record classes. Zero accepts all. */
} FVM_PairedInputSource;


/* EN: Track admitted contact IDs and their mode at begin.
 * RU: Отслеживание допущенных ID контактов и режима при начале. */
typedef struct FVM_PairedInputContact
{
    uint32_t id; /* Provider's nonnegative contact ID. */
    int active; /* Begin observed, end not yet seen. */
    int primary; /* Stable primary flag for this contact. */
    int touch_mode; /* Raw touch events instead of mouse emulation. */
    int emulated; /* This contact actually acquired the primary mouse lane. */
} FVM_PairedInputContact;


/* EN: Owner-only delivery state. No worker holds these fields.
 * RU: Состояние доставки только владельца. Worker эти поля не держит. */
typedef struct FVM_PairedInputDelivery
{
    FVM_KeyboardState keyboard; /* Copied held keys and toggles. */
    FVM_PairedInputContact touches[STYXRPC_INPUT_MAX_CONTACTS]; /* Bounded active contacts. */
    unsigned contacts; /* Verified provider contact bound. */
    int primary; /* A primary down has been delivered. */
    int emulated_primary; /* A touch owns that primary press. */
    int ignore_key_pointer; /* A key must not move a filtered pointer. */
    int middle; /* A middle down has been delivered. */
} FVM_PairedInputDelivery;


/* EN: Zero-initialized session controller. Sticky source failure per movie.
 * RU: Нулевой контроллер сеанса. Ошибка источника фиксируется до нового фильма. */
typedef struct FVM_PairedInput
{
    struct StyxClient *session; /* Borrowed namespace. */
    FVM_PairedInputSource source; /* Paths borrowed for session. */
    FVM_PairedInputWorker *worker; /* Owned worker or NULL. */
    FVM_PairedInputDelivery delivery; /* Owner's input state only. */
    unsigned long epoch; /* Last observed movie generation. */
    unsigned long worker_epoch; /* Generation admitted by worker. */
    int retiring; /* Stop requested; no delivery. */
    int unavailable; /* Terminal source failure for generation. */
    int reset_pending; /* Retire held state before next delivery. */
    int admitted; /* Owner has published verified touch capability. */
    FVM_PairedInputRoute route; /* Last applied source. */
    FVM_PairedInputRoute requested; /* Latest accepted controller request. */
    unsigned granted_kinds; /* Immutable DVI1 launch ceiling / Предел DVI1 при запуске. */
    unsigned requested_kinds; /* Committed only after retirement / Применить после отключения. */
    int switching; /* Both guest routes blocked until reset/retirement. */
    int switch_reset_done; /* Cancel dispatched once at this boundary. */
    unsigned long switch_epoch; /* Generation whose input is being withdrawn. */
} FVM_PairedInput;


/* EN: Parse a nonempty comma list of unique keyboard, mouse and touch classes.
 * Return zero for invalid input. No allocation or mutation.
 * RU: Разобрать непустой список уникальных keyboard, mouse и touch через запятую.
 * При ошибке вернуть ноль. Без выделения памяти и изменения строки. */
unsigned fvm_paired_input_kinds(const char *text);


/* EN: Parse DATA CTL CONTACTS as strict relative paths and 0..16.
 * Output unchanged on invalid input. Borrow paths.
 * RU: Разобрать DATA CTL CONTACTS, относительные пути и 0..16.
 * При ошибке выход не менять, пути заимствовать. */
int fvm_paired_input_parse(FVM_PairedInputSource *source, char *const *args);


/* EN: Poll on movie owner, no network I/O; at most FVM_PAIRED_INPUT_TURN
 * callbacks, each fenced by movie generation. Lower wait_ms for live reader.
 * If changed is nonnull, set it only when input affected the running scene.
 * RU: Опрос владельца без I/O; не более FVM_PAIRED_INPUT_TURN вызовов,
 * каждый ограничен поколением. Сократить wait_ms. Если changed не NULL,
 * выставить его, когда ввод затронул текущую сцену. */
FVM_Result fvm_paired_input_poll(FVM_PairedInput *input, FVM_StyxRpcPlayback *playback,
    int *wait_ms, int *changed);


/* EN: Dispatch one validated copied record on VM owner, using existing Key,
 * Mouse, ClipActions and Touch APIs. Borrow root/context during callback.
 * RU: Доставить одну проверенную запись владельцу через прежние Key, Mouse,
 * ClipActions и Touch API. Заимствовать root/context на вызов. */
FVM_Result fvm_paired_input_deliver(FVM_Context *context, FVM_Object *root,
    FVM_PairedInputDelivery *state, const StyxRpcInputEvent *event);


/* EN: Clear held state without creating synthetic clicks; cancel active
 * drag/press and clear touch declaration on owner. Preserve driver grant.
 * RU: Сбросить удерживаемое состояние без искусственных щелчков, отменить
 * drag/press и снять объявление касаний у владельца. */
FVM_Result fvm_paired_input_reset(FVM_Context *context, FVM_PairedInputDelivery *state);


/* EN: Switch away from local input: clear native/VM state and send one
 * Stage cancel even when the press is owned by a script, not the DVI1 tracker.
 * RU: При уходе с локального ввода очистить состояние и доставить Stage
 * cancel, даже если нажатие удерживает скрипт, а не трекер DVI1. */
FVM_Result fvm_paired_input_reset_local(FVM_Context *context, FVM_PairedInputDelivery *state);


/* EN: Start a copied grant on a worker; no VM pointers. NULL on failure.
 * RU: Запустить worker с копией разрешения, без VM. NULL при ошибке. */
FVM_PairedInputWorker *fvm_paired_input_start(struct StyxClient *, const FVM_PairedInputSource *,
    void (*notify)(void *), void *state);


/* EN: Request cancellation without joining; NULL accepted.
 * RU: Запросить отмену без join; NULL допустим. */
void fvm_paired_input_stop(FVM_PairedInputWorker *);


/* EN: Return nonzero when reader exited or NULL. No blocking.
 * RU: Ненулевое значение после выхода или при NULL. Без блокировки. */
int fvm_paired_input_finished(FVM_PairedInputWorker *);


/* EN: Nonzero after reader revoked the queue, even before its clunk returns.
 * RU: Ненулевое значение после отзыва очереди, даже до ответа clunk. */
int fvm_paired_input_stopped(FVM_PairedInputWorker *);


/* EN: Return nonzero after exact metadata and one data fid were admitted.
 * RU: Ненулевое значение после проверки метаданных и допуска fid данных. */
int fvm_paired_input_admitted(FVM_PairedInputWorker *);


/* EN: Pop one complete event in FIFO order on owner. Zero leaves output unchanged.
 * RU: Снять целое событие по FIFO у владельца. Ноль оставляет выход прежним. */
int fvm_paired_input_take(FVM_PairedInputWorker *, StyxRpcInputEvent *);


/* EN: Stop and join (only on shutdown/after finished), release reader. NULL accepted.
 * RU: Остановить и дождаться (при shutdown/после finished), освободить. NULL допустим. */
void fvm_paired_input_destroy(FVM_PairedInputWorker *);

#ifdef __cplusplus
}
#endif
#endif
