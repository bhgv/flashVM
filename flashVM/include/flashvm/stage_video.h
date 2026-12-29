/* Copyright (c) 2026 bhgv
 * EN: Owner-thread native video planes, independent of the display list and window API.
 * RU: Нативные видеоплоскости потока-владельца, независимо от display list и оконного API.
 */
#ifndef FLASHVM_STAGE_VIDEO_H
#define FLASHVM_STAGE_VIDEO_H /* Public C89 host presentation API. / C89 API хоста. */
#include "flashvm.h"
#include "path.h" /* Host raster surface and affine mapping. / Растр и матрица хоста. */
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_STAGE_VIDEO_MAX_PLANES 4U /* Portable host limit, not a Flash hardware guarantee. */
#define FVM_STAGE_VIDEO_RGBA_BUDGET (64UL * 1024UL * 1024UL) /* Retained per context / На контекст. */


/* EN: Destination rectangle in logical stage pixels, before host viewport mapping.
 * RU: Прямоугольник назначения в логических пикселях сцены до преобразования хоста. */
typedef struct FVM_StageVideoPlacement
{
    double x;      /* Left edge; negative is allowed. / Левая граница. */
    double y;      /* Top edge; negative is allowed. / Верхняя граница. */
    double width;  /* Nonnegative destination width; zero hides. / Ширина; 0 скрывает. */
    double height; /* Nonnegative destination height; zero hides. / Высота; 0 скрывает. */
    int depth;     /* Ascending order, ties by plane index. / Возрастание, затем индекс. */
} FVM_StageVideoPlacement;


#define FVM_STAGE_VIDEO_PAN_MIN (-1.0) /* First source edge / Начальная граница. */
#define FVM_STAGE_VIDEO_PAN_CENTER 0.0 /* Center of crop / Центр области. */
#define FVM_STAGE_VIDEO_PAN_MAX 1.0 /* Last source edge / Последняя граница. */
#define FVM_STAGE_VIDEO_ZOOM_MIN 1.0 /* Entire source (default) / Весь источник. */
#define FVM_STAGE_VIDEO_ZOOM_MAX 8.0 /* Maximum independent axis zoom / Максимум по оси. */


/* EN: Source sampling, separate from the ABI-stable destination placement.
 * RU: Выборка источника отдельно от ABI-стабильной структуры назначения. */
typedef struct FVM_StageVideoSampling
{
    double pan_x;  /* Horizontal pan [-1,1] / Панорама по горизонтали. */
    double pan_y;  /* Vertical pan [-1,1] / Панорама по вертикали. */
    double zoom_x; /* Horizontal magnification [1,8] / Масштаб по горизонтали. */
    double zoom_y; /* Vertical magnification [1,8] / Масштаб по вертикали. */
} FVM_StageVideoSampling;


/* EN: Copied state, no VM pointers or decoder ownership. / Копия без указателей VM. */
typedef struct FVM_StageVideoInfo
{
    unsigned long struct_size;       /* Must be sizeof(FVM_StageVideoInfo). / Размер. */
    unsigned long revision;          /* Nonzero owner-local identity. / Идентификатор контекста. */
    FVM_StageVideoPlacement placement; /* Destination and ordering. / Положение и порядок. */
    int attached;                    /* Whether a source is retained. / Есть удерживаемый источник. */
    FVM_Result frame_status;          /* OK, NOT_FOUND or snapshot error. / Состояние кадра. */
    unsigned int video_width;        /* Source RGBA width, 0 without frame. / Ширина источника. */
    unsigned int video_height;       /* Source RGBA height, 0 without frame. / Высота источника. */
    size_t frame_bytes;              /* Exact required destination length. / Объём кадра. */
} FVM_StageVideoInfo;


/* EN: Set count (0..MAX) of host-managed planes on context's owner thread.
 * Initially zero. Reducing removes higher planes and their roots. No OS call,
 * media decode or hardware claim. Invalid count/lifecycle preserves state.
 * RU: Задать count (0..MAX) плоскостей хоста в потоке владельца context.
 * Начально ноль. Уменьшение удаляет старшие плоскости и корни. Без вызова ОС,
 * декодирования и декларации HW. Неверный count/фаза сохраняют состояние. */
FVM_API FVM_Result fvm_stage_video_configure(FVM_Context *context, unsigned int count);


/* EN: Read configured count into out; no callbacks or ownership transfer.
 * RU: Прочитать число плоскостей в out; без вызовов и передачи владения. */
FVM_API FVM_Result fvm_stage_video_count(FVM_Context *context, unsigned int *out);


/* [GC:] EN: Attach a live same-context NetStream at index; null detaches.
 * Stream is retained until last attachment is removed. Reattaching the
 * same object is a no-op. Invalid index or source leaves state untouched.
 * RU: Привязать живой NetStream того же context к index; null отвязывает.
 * Поток удерживается до последней отвязки. Повторный объект — без изменений.
 * Неверный индекс или источник сохраняет состояние. */
FVM_API FVM_Result fvm_stage_video_attach(FVM_Context *context, unsigned int index, FVM_Object *stream);


/* [GC:] EN: Bind only the currently host-authorized same-context Camera.
 * Null detaches either source. Revocation removes every camera attachment;
 * mute clears pictures while retaining the source. Never opens a device.
 * Invalid arguments leave state unchanged. Owner-thread only.
 * RU: Привязать только текущую разрешённую хостом Camera того же context.
 * Null отвязывает любой источник. Отзыв разрешения удаляет все её связи;
 * mute очищает кадры, сохраняя источник. Не открывает устройство.
 * Ошибки сохраняют состояние. Только поток владельца. */
FVM_API FVM_Result fvm_stage_video_attach_camera(FVM_Context *context, unsigned int index, FVM_Object *camera);


/* EN: Set a finite destination rectangle and depth from borrowed placement;
 * no allocation or script. Invalid values leave previous placement unchanged.
 * RU: Задать конечный прямоугольник и depth из заимствованного placement;
 * без выделения и скрипта. Неверные значения сохраняют прежнее положение. */
FVM_API FVM_Result fvm_stage_video_place(FVM_Context *context, unsigned int index,
    const FVM_StageVideoPlacement *placement);


/* EN: Follow the published picture in AUTO, otherwise rotate clockwise in degrees.
 * RU: AUTO следует за кадром, иначе задайте поворот по часовой стрелке в градусах. */
#define FVM_STAGE_VIDEO_ROTATION_AUTO (-1)


/* EN: Set AUTO, 0, 90, 180 or 270 for one active plane on its owner thread.
 * A change requests redraw. Invalid input preserves placement and revision.
 * RU: В потоке владельца задать AUTO, 0, 90, 180 или 270 для активной плоскости.
 * При изменении запросить перерисовку. Ошибка сохраняет позицию и ревизию. */
FVM_API FVM_Result fvm_stage_video_set_rotation(FVM_Context *context, unsigned int index, int degrees);


/* EN: Read override and resulting clockwise angle into distinct non-null outputs.
 * AUTO uses zero without a frame. Owner thread only. No mutation on error.
 * RU: Прочитать настройку и итоговый угол по часовой стрелке в разные ненулевые
 * адреса. AUTO без кадра даёт ноль. Только поток владельца. Ошибка сохраняет выходы. */
FVM_API FVM_Result fvm_stage_video_get_rotation(FVM_Context *context, unsigned int index,
    int *configured, int *effective);


/* EN: Read source sampling for active plane index into out on owner thread.
 * Defaults pan=(0,0), zoom=(1,1). Invalid arguments preserve out.
 * RU: Прочитать выборку активной плоскости index в out в потоке владельца.
 * По умолчанию pan=(0,0), zoom=(1,1). Ошибки сохраняют out. */
FVM_API FVM_Result fvm_stage_video_get_sampling(FVM_Context *context, unsigned int index,
    FVM_StageVideoSampling *out);


/* EN: Copy valid sampling; invalid or nonfinite values preserve old state.
 * Changed values advance revision and request redraw, without script or decode.
 * RU: Скопировать допустимую выборку; ошибки сохраняют старые значения.
 * Изменение обновляет revision и запрашивает вывод без скрипта и декода. */
FVM_API FVM_Result fvm_stage_video_set_sampling(FVM_Context *context, unsigned int index,
    const FVM_StageVideoSampling *sampling);


/* EN: Read a copied plane descriptor into size-checked out on the owner thread.
 * A missing frame is represented by frame_status, not a failed descriptor read.
 * Errors preserve out. / RU: Скопировать описатель в out с проверкой размера;
 * отсутствие кадра — frame_status, при ошибке out не меняется. */
FVM_API FVM_Result fvm_stage_video_info(FVM_Context *context, unsigned int index, FVM_StageVideoInfo *out);


/* EN: Copy the current revision's straight RGBA8 rows, tightly packed with
 * top-left origin, into dst with capacity bytes. Stale revision -> NOT_FOUND;
 * short/null destination -> INVALID_ARGUMENT. Errors preserve destination.
 * Native trusted host only; never expose this to ActionScript pixel extraction.
 * RU: Скопировать прямой RGBA8 текущего revision плотными строками сверху
 * слева в dst объёмом capacity. Устаревший revision -> NOT_FOUND; короткий
 * или null -> INVALID_ARGUMENT. При ошибке dst не меняется. Только доверенный
 * нативный хост; не использовать для чтения пикселей из ActionScript. */
FVM_API FVM_Result fvm_stage_video_copy(FVM_Context *context, unsigned int index,
    unsigned long revision, void *dst, size_t capacity);

#define FVM_STAGE_VIDEO_MAX_RASTER_SIDE 4096U /* Max destination extent / Размер растра. */


/* EN: Composite current plane snapshots over dst, before ordinary Stage
 * display-list rendering. view maps logical stage pixels to dst pixels.
 * Nearest sampling at pixel centers, source-over, depth/index order, clipped
 * to dst. Missing/hidden/failed frames are skipped. No allocation, callbacks,
 * guest references or clearing. Invalid surface/view/visible geometry returns
 * INVALID_ARGUMENT before writing; owner thread outside GC/teardown only.
 * RU: Наложить снимки плоскостей на dst перед обычной отрисовкой Stage.
 * view переводит логические пиксели сцены в пиксели dst. Ближайшая выборка
 * по центру пикселя, source-over, порядок глубина/индекс, отсечение по dst.
 * Отсутствующие/скрытые/ошибочные кадры пропускаются. Без выделения,
 * callback, ссылок гостя и очистки. Неверный растр/матрица/геометрия
 * -> INVALID_ARGUMENT до записи; только владелец вне GC/завершения. */
FVM_API FVM_Result fvm_stage_video_composite(FVM_Context *context, FVM_RasterSurface *dst,
    const FVM_Affine *view);

#ifdef __cplusplus
}
#endif
#endif
