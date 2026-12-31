/* Copyright (c) 2026 bhgv
 * EN: Focused SDL2 terminal producer for the existing DisVM DVI1 files.
 * RU: SDL2-источник выделенного окна для существующих файлов DVI1 DisVM.
 */
#ifndef DVM_MEDIA_INPUT_SDL_H
#define DVM_MEDIA_INPUT_SDL_H
#include "input_tree.h"
#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DVM_SDL_INPUT_QUEUE 128U /* Complete records; overflow retires the fid. */
#define DVM_SDL_INPUT_MAX_EXTENT 8388608U /* Largest positive Q24.8 stage extent. */

typedef struct DvmSdlInput DvmSdlInput; /* Owned source; tree borrows it. */


/* EN: Host-supplied viewport in window units, not renderer/drawable pixels.
 * RU: Область вывода от хоста в единицах окна, не пикселях drawable. */
typedef struct DvmSdlInputView
{
    int window_width;  /* Positive native window width (touch normalization). */
    int window_height; /* Positive native window height. */
    int x;             /* Stage viewport left; may be negative. */
    int y;             /* Stage viewport top; may be negative. */
    int width;         /* Positive viewport width in window units. */
    int height;        /* Positive viewport height in window units. */
} DvmSdlInputView;


/* EN: Affine event-coordinate to stage-coordinate mapping. SDL logical
 * filtering may already have converted mouse/touch coordinates.
 * RU: Аффинное отображение координат событий в сцену. SDL мог уже
 * преобразовать координаты мыши/касания логическим фильтром. */
typedef struct DvmSdlInputTransform
{
    int touch_width;  /* Positive units covered by normalized touch X. */
    int touch_height; /* Positive units covered by normalized touch Y. */
    double scale_x;   /* Stage pixels per event unit. */
    double scale_y;   /* Stage pixels per event unit. */
    double offset_x;  /* Stage origin of event coordinate zero. */
    double offset_y;  /* Stage origin of event coordinate zero. */
} DvmSdlInputTransform;


/* EN: Allocate an initially unbound publication with 0..16 contacts.
 * May admit data before the host window exists; no input until bind.
 * RU: Создать пока не связанный источник на 0..16 касаний. Допускает
 * открытие данных до окна хоста; ввода до bind нет. */
DvmSdlInput *dvm_sdl_input_create_unbound(unsigned contacts);


/* EN: Select a nonzero window and fixed extent; focus 0/1. All zero
 * arguments detach. Changed binding discards old mapper/FIFO and sends
 * RESET for a live fid. Same binding leaves transitions intact. 1 success,
 * 0 invalid, permanent retirement or live terminal fault. Host owner only.
 * RU: Выбрать ненулевое окно и размеры, фокус 0/1. Все нули — отвязка.
 * Смена очищает mapper/FIFO и выдаёт RESET живому fid. Та же привязка
 * сохраняет переходы. 1 успех, 0 ошибка/отзыв. Только владелец хоста. */
int dvm_sdl_input_bind(DvmSdlInput *source, Uint32 window_id, unsigned width,
    unsigned height, int focused);


/* EN: Feed one borrowed SDL event with an explicit affine transform.
 * Result/ownership as feed; NULL transform only for non-coordinate events.
 * RU: Передать заимствованное событие SDL с явным преобразованием.
 * Результат и владение как feed; NULL только без координат. */
int dvm_sdl_input_feed_transformed(DvmSdlInput *source, const SDL_Event *event,
    const DvmSdlInputTransform *transform);


/* EN: Create one explicitly selected nonzero SDL window ID with stage
 * dimensions and 0..16 contacts, initial focus 0/1. No SDL video calls.
 * Caller owns result; NULL on invalid input/alloc/synchronization failure.
 * RU: Создать источник ненулевого ID окна, размера сцены и 0..16 контактов,
 * начальный фокус 0/1. Без вызовов SDL video. Результат собственный;
 * NULL при ошибке параметров, памяти, синхронизации. */
DvmSdlInput *dvm_sdl_input_create(Uint32 window_id, unsigned width, unsigned height,
    unsigned contacts, int focused);


/* EN: Host event thread submits one borrowed SDL event and optional view
 * (required for mouse/touch coordinates). 1 queued, 0 ignored, -1 terminal
 * fault. Does not poll, change SDL state or invoke VM; bounded mutex only.
 * RU: Поток событий хоста передаёт заимствованное событие и view (нужен
 * для координат). 1 помещено, 0 пропущено, -1 терминальная ошибка.
 * Без опроса SDL, изменения его состояния и вызовов VM; короткий mutex. */
int dvm_sdl_input_feed(DvmSdlInput *source, const SDL_Event *event, const DvmSdlInputView *view);


/* EN: Thread-safe readiness observation (live data fid and no terminal fault).
 * Borrow source; 0 means no capture or retired; not a new permission.
 * RU: Потокобезопасное наблюдение допуска (живой fid без ошибки).
 * Источник заимствован; 0 — нет захвата либо отозван, не новое разрешение. */
int dvm_sdl_input_admitted(DvmSdlInput *source);


/* EN: Permanently withdraw this publication, discard pending records and
 * wake reader. Safe while the server operates; no future data opens.
 * RU: Окончательно отозвать публикацию, удалить ожидающие записи и
 * разбудить чтение. Допустимо при работающем сервере; новых открытий нет. */
void dvm_sdl_input_retire(DvmSdlInput *source);


/* EN: Free source after all host calls, server and tree have stopped.
 * NULL accepted; caller must join both sides before destroy.
 * RU: Освободить после завершения вызовов хоста, сервера и дерева.
 * NULL допустим; вызывающий обязан дождаться обеих сторон. */
void dvm_sdl_input_destroy(DvmSdlInput *source);

/* EN: Create read-only DVI1 publication with source's exact contact bound.
 * Borrow source until tree destruction; result owned, NULL on failure.
 * RU: Создать публикацию DVI1 с точным числом контактов источника.
 * Источник заимствован до уничтожения дерева; результат собственный/NULL. */
DvmInputTree *dvm_sdl_input_tree_create(DvmSdlInput *source);

#ifdef __cplusplus
}
#endif
#endif
