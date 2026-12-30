/* SDL2 presentation boundary; VM and command parsing do not depend on SDL types. */
#ifndef FVM_DESKTOP_WINDOW_H
#define FVM_DESKTOP_WINDOW_H
#include "flashvm/host.h"
#include "flashvm/value.h"
#include "flashvm/keyboard.h"
#include "flashvm/mouse.h"
#include "flashvm/input.h"

#define FVM_DESKTOP_PENDING_EVENTS 128U /* Fixed main-thread FIFO capacity; overflow is an explicit error. */
#define FVM_DESKTOP_EVENT_BATCH 64U     /* Maximum SDL records handled by one owner-thread poll. */
#define FVM_DESKTOP_TOUCH_MOUSE_HINT "SDL_TOUCH_MOUSE_EVENTS" /* Disable generated mouse duplicates. */
#define FVM_DESKTOP_MOUSE_TOUCH_HINT "SDL_MOUSE_TOUCH_EVENTS" /* Disable generated finger duplicates. */
#define FVM_DESKTOP_EVENT_KEY 1U                              /* Shared FIFO keyboard variant. */
#define FVM_DESKTOP_CURSOR_UNSET (-1)                         /* No native cursor state captured/applied yet. */
#define FVM_DESKTOP_EVENT_WHEEL 3U                            /* Vertical wheel entry in the shared native FIFO. */
#define FVM_DESKTOP_WHEEL_LINES_PER_UNIT 3.0                  /* Explicit host scroll-line policy per SDL unit. */
#define FVM_DESKTOP_EVENT_MOUSE 2U                            /* Shared FIFO primary-pointer variant. */
#define FVM_DESKTOP_EVENT_TEXT 4U                             /* Committed UTF-8 input for an opted-in scene. */
#define FVM_DESKTOP_EVENT_FOCUS 5U                            /* Focus gain or loss in the opted-in FIFO. */
#define FVM_DESKTOP_EVENT_CLOSE 6U                            /* Ask the opted-in application to close. */
#define FVM_DESKTOP_EVENT_RESIZE 7U                           /* Copied native width/height in window pixels. */
#define FVM_DESKTOP_EVENT_TOUCH 8U                            /* Multi-contact transition owned by the scene. */
#define FVM_DESKTOP_TOUCH_GROW 4U                             /* Two contacts have widened one step. */
#define FVM_DESKTOP_TOUCH_SHRINK 5U                           /* Two contacts have narrowed one step. */
#define FVM_DESKTOP_TOUCH_CANCEL 6U                           /* Additional contacts cancel provisional input. */
#define FVM_DESKTOP_INPUT_UTF8 32U                            /* SDL2 text packet, including the terminator. */
#define FVM_DESKTOP_MAX_PIXELS 4096U                          /* Match the current rasterizer coordinate extent. */
#define FVM_DESKTOP_RED 0U                                    /* Red offset in a packed RGBA pixel. */
#define FVM_DESKTOP_GREEN 1U                                  /* Green offset in a packed RGBA pixel. */
#define FVM_DESKTOP_BLUE 2U                                   /* Blue offset in a packed RGBA pixel. */
#define FVM_DESKTOP_ALPHA 3U                                  /* Alpha offset in a packed RGBA pixel. */
#define FVM_DESKTOP_WHITE 255U                                /* Default white stage color channel. */
#define FVM_DESKTOP_OPAQUE 255U                               /* Default fully opaque stage alpha. */
#define FVM_DESKTOP_RGBA_BYTES 4U                             /* Packed straight-alpha bytes per pixel. */
#define FVM_DESKTOP_MILLISECONDS 1000.0                       /* Convert seconds to scheduler milliseconds. */
#define FVM_DESKTOP_LATE_FRAMES 4.0     /* Reset an excessively late deadline without skipping VM ticks. */
#define FVM_DESKTOP_KEY_LEFT 37         /* Flash-style code for the left arrow. */
#define FVM_DESKTOP_KEY_UP 38           /* Flash-style code for the up arrow. */
#define FVM_DESKTOP_KEY_RIGHT 39        /* Flash-style code for the right arrow. */
#define FVM_DESKTOP_KEY_DOWN 40         /* Flash-style code for the down arrow. */
#define FVM_DESKTOP_KEY_ASCII_LIMIT 128 /* Non-ASCII/non-arrow keys report code zero. */
#define FVM_DESKTOP_BUTTON_LEFT 1U      /* HostInput buttons bit for the primary pointer button. */
#define FVM_DESKTOP_BUTTON_MIDDLE 2U    /* HostInput buttons bit for the middle pointer button. */
#define FVM_DESKTOP_BUTTON_RIGHT 4U     /* HostInput buttons bit for the secondary pointer button. */


/* Copied main-thread input state, with counters preserving taps between movie ticks. */
typedef struct FVM_DesktopInput
{
    FVM_KeyboardState keyboard;        /* Full held-key/toggle snapshot for standard Key polling. */
    double x, y;                       /* Logical stage pixels, before authored stage-origin restoration. */
    int left, right, up, down, space;  /* Held directional/space keys, cleared on focus loss. */
    int key_code, key_down;            /* Latest key transition: ASCII uppercase/digits or arrow 37..40. */
    unsigned int buttons;              /* Held pointer-button bits; no global OS mouse capture. */
    unsigned long clicks, key_presses; /* Counts of physical down transitions, excluding key repeats. */
} FVM_DesktopInput;
typedef struct FVM_DesktopWindow FVM_DesktopWindow;

/* EN: Copy counted UTF-8 bytes to the system clipboard on the SDL owner.
 * RU: Скопировать строку UTF-8 заданной длины в системный буфер из потока SDL. */
int fvm_desktop_window_copy_text(FVM_DesktopWindow *, const char *, size_t);

/* EN: Read bounded system clipboard text into an owned VM value, including empty text.
 * RU: Прочитать системный буфер заданного предельного размера в значение VM, включая пустой текст. */
FVM_Result fvm_desktop_window_paste_text(FVM_DesktopWindow *, FVM_Context *, FVM_Value *);

#define FVM_DESKTOP_CLIPBOARD_CLICK (~0U) /* Paired primary release, distinct from every native key code. */


/* EN: Consume a single paired clipboard action during its input callback. A primary release
 * accepts either direction. A shortcut accepts only the direction indicated by its key.
 * RU: Принять одну команду буфера парного стола в обработчике ввода. Отпускание основной
 * кнопки допускает оба направления, сочетание клавиш — только указанное клавишей. */
int fvm_desktop_window_clipboard_key(FVM_DesktopWindow *view, int reading);

/* EN: Ask the OS to open an HTTPS documentation URL on the SDL owner.
 * RU: Попросить ОС открыть адрес документации HTTPS из потока SDL. */
int fvm_desktop_window_open_reference(FVM_DesktopWindow *, const char *, size_t);

/* EN: Coalesce the captured primary mouse moves on the SDL owner.
 * The primary release disables this mode before subsequent events are copied.
 * RU: Объединять движения захваченной мыши у владельца SDL.
 * Отпускание основной кнопки снимает режим перед последующими событиями. */
void fvm_desktop_window_drag_motion(FVM_DesktopWindow *view, int enabled);


/* EN: Coalesce adjacent passive mouse motion on the paired movie preview window.
 * RU: Объединять соседние движения без кнопок в парном окне предпросмотра. */
void fvm_desktop_window_preview_hover(FVM_DesktopWindow *view, int enabled);


/* EN: Copy one opted-in ordered event, independent of SDL and the VM heap.
 * RU: Копия события в порядке приёма, независимая от SDL и кучи VM. */
typedef struct FVM_DesktopHostEvent
{
    unsigned int kind; /* FVM_DESKTOP_EVENT_* variant. */
    unsigned int code; /* Virtual key, pointer button, contact count/gesture, or zero. */
    int phase;         /* Mouse event type or pressed/focused Boolean. */
    double x, y;      /* Logical pointer pixels, or width/height for a resize. */
    double wheel;     /* Signed vertical scroll in lines. */
    int control;      /* Control modifier at the event's position in the queue. */
    int from_touch;   /* Single-finger origin of this pointer transition. */
    unsigned long time_ms; /* SDL pointer timestamp in milliseconds, modulo 2^32. */
    char text[FVM_DESKTOP_INPUT_UTF8]; /* Terminated committed UTF-8. */
} FVM_DesktopHostEvent;


/* EN: Suppress native guest key/pointer/text/touch events. Keep window
 * lifecycle and presentation. Owner only; clear pending transitions on change.
 * RU: Запретить нативные события клавиш/мыши/текста/касания гостя.
 * Сохранить lifecycle и показ; у владельца сбросить очередь при смене. */
void fvm_desktop_window_block_guest_input(FVM_DesktopWindow *, int enabled);


/* EN: Select script-polled input on this window, clearing old-mode transitions on change.
 * RU: Выбрать опрос событий сценой, сбросив события прошлого режима при переключении. */
void fvm_desktop_window_host_input(FVM_DesktopWindow *, int enabled);

/* EN: Route paired Escape, clipboard shortcuts and opted-in close requests on the SDL owner.
 * RU: Доставлять Escape, команды буфера и запрос закрытия парной сцене в потоке SDL. */
void fvm_desktop_window_stage_shortcuts(FVM_DesktopWindow *view, int enabled, int handles_close);


/* EN: Enable two-axis input for the paired Stage. A source hit may take the
 * current precise sample once, with compatible queued samples at that point.
 * RU: Подключить обе оси парной сцены. Редактор может один раз взять текущий
 * точный отсчёт вместе с совместимыми отсчётами в той же точке. */
void fvm_desktop_window_stage_wheel_axes(FVM_DesktopWindow *, int enabled);
size_t fvm_desktop_window_source_wheel(FVM_DesktopWindow *, double *horizontal, double *vertical);


/* EN: Copy/pop the oldest opted-in event matching kind (zero accepts any).
 * Return zero without changing the FIFO or out if the head does not match.
 * RU: Снять копию первого события, совпадающего с kind (ноль допускает любое).
 * При несовпадении головы вернуть ноль, сохранив очередь и out. */
int fvm_desktop_window_take_input(FVM_DesktopWindow *, unsigned kind, FVM_DesktopHostEvent *out);


/* EN: Fold consecutive same-direction wheel entries at event's point. SDL owner only.
 * RU: Сложить соседние события колеса в том же направлении и точке. Только поток SDL. */
double fvm_desktop_window_coalesce_wheel(FVM_DesktopWindow *, const FVM_DesktopHostEvent *);

/* EN: Check whether window has queued host input without consuming an event. Owner thread.
 * RU: Проверить очередь ввода window, не снимая событие. Поток владельца окна. */
int fvm_desktop_window_has_input(const FVM_DesktopWindow *window);


/* EN: Replace a copied move with the last point before a button change,
 * other transition or direction reversal. x/y are the previous point of
 * the same contact. Called on the window owner.
 * RU: Оставить последнюю точку до смены кнопки, другого перехода или разворота.
 * x/y — предыдущая точка того же контакта. Вызывается у владельца окна. */
void fvm_desktop_window_latest_motion(FVM_DesktopWindow *view, FVM_DesktopHostEvent *event, double x, double y);


/* EN: Read the window owner's serial for newly queued or coalesced input.
 * RU: Прочитать номер новых или объединённых событий у владельца окна. */
unsigned long fvm_desktop_window_input_serial(const FVM_DesktopWindow *);


/* EN: Publish SDL viewport dimensions to Stage. Use classic layout unless the scene owns input
 * and presentation. Owner thread; can run resize handlers and repaint the current texture.
 * RU: Передать размер области SDL в Stage. Применить классическое размещение, если вводом
 * и показом не управляет сцена. Поток ВМ; возможны вызовы слушателей и повторный показ. */
FVM_Result fvm_desktop_window_sync_stage(FVM_DesktopWindow *, FVM_Context *);


/* EN: Prepare an owned heap raster and an authored transform for desktop presentation.
 * In noScale, expand the raster to the visible area, up to the renderer's extent limit.
 * RU: Подготовить принадлежащий плееру растр и преобразование для вывода. В noScale
 * расширить растр до видимой области в пределах возможностей отрисовщика. */
int fvm_desktop_window_stage_raster(FVM_DesktopWindow *, FVM_RasterSurface *, FVM_Affine *);


/* EN: Set the borrowed UTF-8 native caption on the SDL owner thread.
 * RU: Установить системный заголовок UTF-8 в потоке SDL. */
void fvm_desktop_window_set_title(FVM_DesktopWindow *, const char *);


/* EN: Follow native window pixels within the movie's min/max extent. A zero minimum restores fixed-stage input.
 * RU: Следовать пикселям окна в пределах фильма. Нулевой минимум возвращает ввод фиксированной сцены. */
int fvm_desktop_window_follow_size(FVM_DesktopWindow *, unsigned min_width, unsigned min_height,
    unsigned max_width, unsigned max_height);


/* EN: Replace the live texture extent on the window owner; keep the OS window and input queue.
 * RU: Заменить размер текстуры у владельца, сохраняя окно ОС и очередь ввода. */
int fvm_desktop_window_canvas(FVM_DesktopWindow *, unsigned width, unsigned height);


/* Acquire private timer/video SDL references on the main thread and own presentation objects.
 * Host subsystem references survive success, failed initialization and close. */
FVM_DesktopWindow *fvm_desktop_window_open(const char *, unsigned int, unsigned int);


/* Acquire only a private SDL timer reference: no video, events, cursor or native window.
 * Geometry must be nonzero and bounded by MAX_PIXELS. Owner-thread use only. */
FVM_DesktopWindow *fvm_desktop_window_open_offscreen(unsigned int width, unsigned int height);


/* Upload/present and retain one owned packed RGBA snapshot; source bytes are borrowed
 * only during this call. Closing the window releases the native copy. */
int fvm_desktop_window_present(FVM_DesktopWindow *, const FVM_RasterSurface *, size_t byte_count);

/* Update camera damage in the retained texture. With exchange enabled, a changed
 * packed frame may trade its malloc-owned pixels for the previous packed buffer. */
int fvm_desktop_window_present_delta(FVM_DesktopWindow *, FVM_RasterSurface *, size_t byte_count, int exchange);

/* EN: Copy only the initialized half-open region into the retained output and texture.
 * RU: Скопировать только указанную инициализированную область в сохранённый кадр и текстуру. */
int fvm_desktop_window_present_region(FVM_DesktopWindow *, const FVM_RasterSurface *, const int edges[4]);


/* Handle at most EVENT_BATCH records. Wait only after draining below that budget;
 * return zero on close/Escape. Remaining events stay queued for the next VM turn. */
int fvm_desktop_window_events(FVM_DesktopWindow *, int timeout_ms);

/* EN: Wait for an SDL event or a real deadline, then drain a bounded ready batch.
 * Set woke when the caller's reserved event is removed. Negative timeout waits indefinitely.
 * RU: Ждать события SDL или срока, затем снять ограниченную готовую пачку.
 * Установить woke при снятии зарезервированного события. Отрицательный срок означает без ограничения. */
int fvm_desktop_window_wait(FVM_DesktopWindow *, int timeout_ms, unsigned wake_type, int *woke);


/* EN: Declare cursor capability before any movie execution. Offscreen reports false.
 * RU: Объявить возможности указателя до исполнения фильма. Offscreen объявляет false. */
FVM_Result fvm_desktop_window_bind_cursor(FVM_DesktopWindow *, FVM_Context *);


/* EN: Apply VM visibility and standard shape on the SDL owner thread.
 * A shape lease ends on focus loss, background, AUTO or close. The embedding host
 * retains any borrowed baseline cursor for the lease lifetime.
 * RU: Применить видимость и форму в потоке SDL. Владение формой завершается
 * при потере фокуса, background, AUTO или close. Хост сохраняет заимствованный
 * исходный курсор до завершения владения. */
FVM_Result fvm_desktop_window_sync_cursor(FVM_DesktopWindow *, FVM_Context *);


/* Read a latched input/presentation failure; independent of the events close result. */
FVM_Result fvm_desktop_window_status(FVM_DesktopWindow *);


/* Copy current input state without retaining caller storage or entering the VM. */
void fvm_desktop_window_input(FVM_DesktopWindow *, FVM_DesktopInput *);
/* Deliver queued native snapshots in order on the VM owner thread, before its next tick.
 * Focus loss cancels pending transitions. Errors consume the current event and retain later ones.
 */
/* Supply a borrowed, pinned scene root for retained records then eligible named input methods.
 * The root must belong to context and outlive this synchronous main-thread pump.
 * Keyboard observers precede scene methods without an extra implicit focused-clip call. */
FVM_Result
fvm_desktop_window_pump_clip_input(FVM_DesktopWindow *, FVM_Context *, FVM_Object *, double origin_x, double origin_y);


FVM_Result fvm_desktop_window_pump_input(FVM_DesktopWindow *, FVM_Context *, double origin_x, double origin_y);


/* Compatibility internal entrypoint: deliver the same shared FIFO with zero stage origin. */
FVM_Result fvm_desktop_window_pump_keyboard(FVM_DesktopWindow *, FVM_Context *);


/* Read whether the Android application is foreground; ordinary desktop focus loss only clears held
 * input. */
int fvm_desktop_window_active(FVM_DesktopWindow *);


/* Read monotonic elapsed milliseconds from SDL's performance counter. */
double fvm_desktop_now(void);


/* Report the latest SDL failure while the backend remains initialized. */
const char *fvm_desktop_window_error(void);


/* Release owned presentation objects and SDL references; never call process-global SDL_Quit.
 * Null is accepted. This does not provide an embedded foreign-window event router. */
void fvm_desktop_window_close(FVM_DesktopWindow *);
#endif
