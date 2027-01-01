/* Copyright (c) 2026 bhgv
 * EN: Detached movie raster work for the paired FlashVM owner and raster worker.
 * RU: Независимая задача растеризации фильма для владельца FlashVM и рабочего потока.
 */
#ifndef FVM_MOVIE_RASTER_H
#define FVM_MOVIE_RASTER_H
#include "flashvm/movie_raster.h"
#include "flashvm/graphics_mesh.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_MovieDrag FVM_MovieDrag; /* Frozen layers from one displayed recording. */
typedef struct FVM_MovieCamera FVM_MovieCamera; /* Stationary layers and two viewport-sized table planes. */

/* EN: Append a detached copy of device-space mesh and optional texture.
 * Borrowed inputs only during the call; replay uses the same raster C API.
 * Budget is the per-replay clipped candidate-pixel limit, not a byte limit.
 * RU: Добавить независимую копию mesh устройства и необязательной текстуры.
 * Входы заимствуются на время вызова; повторный вывод через тот же raster C API.
 * max_work — лимит отсечённых пикселей на вывод, не лимит байтов. */
FVM_Result fvm_movie_raster_mesh(FVM_MovieRaster *job, const FVM_GraphicsMesh *mesh,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap, unsigned long max_work);

#define FVM_DESKTOP_RASTER_WINDOWS (-1)  /* Contains all panes assembled from tiles. */
#define FVM_DESKTOP_RASTER_FIXED (-2)    /* Begins the fixed layer above movable panes. */
#define FVM_DESKTOP_RASTER_FLOATING (-3) /* Begins the floating layer above document panes. */
#define FVM_DESKTOP_RASTER_INDICATOR (-4) /* Dynamic viewport outline among the stationary layers. */
#define FVM_DESKTOP_RASTER_PROJECT_ROWS 64 /* Fixed result list with an owner-supplied content revision. */
#define FVM_DESKTOP_RASTER_SHELF_CARDS 65 /* Fixed left shelf card strip. */
#define FVM_DESKTOP_RASTER_MAX_KEY 65535 /* Largest positive pane key accepted by the host. */

/* EN: Borrow one owner-side model slot during desktop capture.
 * RU: На время записи использовать один слой модели владельца. */
typedef struct FVM_ModelSplit
{
    /* [GC:] EN: Synchronous owner callback. Do not retain VM pointers.
     * RU: Синхронный вызов владельца без сохранения указателей VM. */
    int (*stage)(void *, FVM_Context *, FVM_Object *, const double *, int, int, int, unsigned, unsigned);
    void *host; /* Owner window / Окно владельца. */
    size_t cut; /* Zero or one-based position / Ноль или позиция от единицы. */
} FVM_ModelSplit;


/* EN: Owner-certified reuse across a capture. A supplied clean_keys list restricts
 * reuse to those panes. Without that list the owner supplies all changed panes in
 * dirty_keys. Dirty keys always win. Fixed layers are captured normally. The base
 * recording is borrowed only during capture and must have been presented.
 * RU: Переиспользование, подтверждённое владельцем. Если задан clean_keys,
 * переиспользуются только перечисленные окна. Иначе владелец указывает все
 * изменившиеся окна в dirty_keys. Изменения имеют приоритет. Неподвижные слои
 * пишутся заново. Показанная запись base заимствуется только на время захвата. */
typedef struct FVM_DesktopCapture
{
    const FVM_MovieRaster *base; /* Borrowed immutable desktop and pane pixels. */
    const unsigned *dirty_keys;  /* Borrowed list of changed pane keys. */
    size_t dirty_count;          /* Number of changed keys. */
    const unsigned *clean_keys;  /* Optional whitelist supplied by a scoped owner. */
    size_t clean_count;          /* Number of keys in the supplied whitelist. */
    FVM_ModelSplit *model;      /* Optional owner-only overlay / Слой владельца. */
} FVM_DesktopCapture;


/* EN: Capture the live scene with certified pane reuse, leaving only detached data in out.
 * RU: Записать сцену с подтверждённым переиспользованием, оставив в out независимые данные. */
FVM_Result fvm_movie_raster_capture_desktop(FVM_Context *context, FVM_Object *root, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, const FVM_DesktopCapture *reuse,
    FVM_MovieRaster **out);


/* EN: Draw the paints separated by a model to two disjoint RGBA buffers.
 * RU: Вывести команды до и после модели в два отдельных буфера RGBA. */
FVM_Result fvm_movie_raster_draw_split(const FVM_MovieRaster *, size_t,
    FVM_RasterSurface *, FVM_RasterSurface *);


/* EN: Return the number of skipped subtrees in a completed capture, or zero for NULL.
 * RU: Вернуть число пропущенных поддеревьев завершённой записи или ноль для NULL. */
size_t fvm_movie_raster_reused_panes(const FVM_MovieRaster *);
size_t fvm_movie_raster_reused_crops(const FVM_MovieRaster *);

/* EN: Set the paired editor's completed gutter generation on native clip state.
 * RU: Сохранить поколение готовой колонки парного редактора в нативном состоянии клипа. */
FVM_Result fvm_movieclip_stamp_source_gutter(FVM_Context *, FVM_Object *, unsigned long revision);


/* EN: Report whether capture skipped the fixed project result list.
 * RU: Сообщить, пропустил ли захват неподвижный список результатов проекта. */
int fvm_movie_raster_reused_project_rows(const FVM_MovieRaster *);


/* EN: Worker timings for detached desktop replay. Zero fields have no sample.
 * RU: Замеры вывода независимого кадра на рабочем потоке. Ноль означает отсутствие замера. */
typedef struct FVM_DesktopRasterStats
{
    double raster_ms;  /* Build dirty panes and fixed planes, or replay a vector frame. */
    double compose_ms; /* Compose the finished planes into the destination. */
} FVM_DesktopRasterStats;


/* EN: Render the detached recording into the matching surface. Optionally write
 * phase timings to stats. The caller owns both the recording and destination.
 * RU: Отрисовать независимую запись в поверхность того же размера. Если задан
 * stats, записать замеры фаз. Записью и назначением владеет вызывающий. */
FVM_Result fvm_movie_raster_draw_desktop_profiled(FVM_MovieRaster *, FVM_RasterSurface *, FVM_DesktopRasterStats *);


/* EN: Test whether the recording contains a movable subtree and its table boundary.
 * RU: Проверить наличие подвижного поддерева и границы его слоя. */
int fvm_movie_raster_can_drag(const FVM_MovieRaster *, unsigned key, double x, double y, double right_inset, int whole_pane);

/* EN: Rasterize frozen layers once on a worker. The caller owns a successful result.
 * The recording must outlive the result.
 * RU: Растеризовать слои один раз в потоке. Результат принадлежит вызывающему.
 * Запись должна жить дольше результата. */
FVM_Result fvm_movie_drag_prepare(const FVM_MovieRaster *, unsigned key, FVM_MovieDrag **);

/* EN: Composite frozen layers. Deltas move the pane or extend its bottom-right corner in screen pixels.
 * RU: Собрать замороженные слои. Приращения сдвигают окно или растягивают его правый нижний угол в пикселях. */
FVM_Result fvm_movie_drag_draw(const FVM_MovieDrag *, int dx, int dy, int hidden, int resize, FVM_RasterSurface *);

/* EN: Position of a drag preview relative to its frozen pane.
 * RU: Положение предпросмотра относительно замороженной панели. */
typedef struct FVM_DesktopDragPose
{
    int dx, dy;  /* Integer displacement or extent delta. */
    int hidden;  /* Whether the pane is docked out of the picture. */
    int resize;  /* Interpret displacement as an extent change. */
} FVM_DesktopDragPose;


/* EN: Paint only the union of the previous and current pane footprints.
 * Edges are clipped to dst and pixels outside those edges are untouched.
 * RU: Отрисовать только объединение прежней и новой областей панели.
 * Границы отсекаются по dst, пиксели вне области сохраняются. */
FVM_Result fvm_movie_drag_draw_damage(const FVM_MovieDrag *, const FVM_DesktopDragPose *previous,
    const FVM_DesktopDragPose *next, FVM_RasterSurface *dst, int edges[4]);


/* EN: Convert a preview move to device pixels using the pane's retained origin.
 * The recording may contain raw drawing commands or reusable table tiles.
 * RU: Перевести сдвиг предпросмотра в пиксели устройства от сохранённой
 * позиции окна. Подходят команды рисования и готовые плитки стола. */
int fvm_movie_drag_preview_translation(const FVM_MovieRaster *, unsigned key,
    double dx, double dy, int *x, int *y);

/* EN: Convert a snapped move to a pixel displacement when all table tiles are
 * reusable. Return zero if the caller must capture the full scene.
 * RU: Перевести привязанный к столу сдвиг в пиксели при полном кэше плиток.
 * Вернуть ноль, если нужно заново записать полный снимок. */
int fvm_movie_drag_translation(const FVM_MovieRaster *, unsigned key, double dx, double dy, int *x, int *y);

/* EN: Commit the validated translation and new depth or hide the pane. Rebase
 * the optional frozen planes for this same pane when the owner presents the drop.
 * The owner has exclusive access to both inputs.
 * RU: У владельца после показа принять проверенный сдвиг и глубину или скрыть
 * панель. Обновить начало имеющихся слоёв той же панели при исключительном доступе. */
void fvm_movie_drag_place(FVM_MovieRaster *, unsigned key, double dx, double dy, int x, int y, int hidden,
    FVM_MovieDrag *);

/* EN: Release frozen layers after their last draw. / RU: Освободить слои после последнего кадра. */
void fvm_movie_drag_destroy(FVM_MovieDrag *);

/* EN: Check whether a full, detached desktop can supply reusable camera paints.
 * RU: Проверить, пригодна ли полная независимая запись стола для смещения. */
int fvm_movie_camera_usable(const FVM_MovieRaster *);

/* EN: Draw the table at the absolute device origin (x, y). Reuse pixels from
 * the previous view and paint the exposed strips. The worker exclusively owns
 * the cache slot during the call. Keep base alive until the cache is retired.
 * A nonnull damage receives device edges [left, top, right, bottom] for a partial
 * output or -1 in damage[0] for a full output. Reuse only after each result is presented.
 * RU: Нарисовать стол в экранных координатах (x, y), используя пиксели
 * прошлого вида и дорисовывая открывшиеся полосы. Слот кэша принадлежит потоку
 * на время вызова. Хранить base до освобождения кэша. Ненулевой damage
 * получает границы частичного вывода в пикселях или -1 в damage[0] для
 * полного кадра. Показать каждый результат до повторного использования. */
FVM_Result fvm_movie_camera_draw(FVM_MovieCamera **, const FVM_MovieRaster *base,
    const FVM_MovieRaster *indicator, double x, double y, FVM_RasterSurface *, int damage[4]);

/* EN: Build a detached desktop at the last rendered camera origin using cached tiles.
 * Return an owned snapshot or NULL for an incomplete cache. x and y match that draw.
 * RU: Собрать независимый стол из плиток в последней отрисованной позиции камеры.
 * Вернуть снимок во владение вызывающего либо NULL. Координаты совпадают с позицией отрисовки. */
FVM_MovieRaster *fvm_movie_camera_settle(const FVM_MovieCamera *, const FVM_MovieRaster *indicator,
    double x, double y);

/* EN: Destroy camera planes once the worker has returned them.
 * RU: Освободить слои после завершения рабочего потока. */
void fvm_movie_camera_destroy(FVM_MovieCamera *);

/* EN: Location of one copied pane in the painter's stack and its screen rectangle.
 * RU: Положение записанной панели в стеке рисования и её экранный прямоугольник. */
typedef struct FVM_DesktopDamage
{
    size_t index; /* Painter stack index. */
    int x, y;     /* Tile origin, possibly outside the viewport. */
    unsigned width, height; /* Tile size including the antialias margin. */
} FVM_DesktopDamage;

/* EN: Refresh cached bounds by index, looking up key only when the stack has moved.
 * RU: Освежить границы по индексу. Искать ключ только при изменении стека. */
int fvm_movie_raster_pane_damage(const FVM_MovieRaster *, unsigned key, FVM_DesktopDamage *);

/* EN: Render an independent card strip, then adopt it on the display owner
 * against the currently displayed layers. The returned damage is half-open.
 * RU: Растеризовать отдельную полосу карточек, затем принять её в потоке
 * отображения поверх текущих слоёв. Границы области полуоткрытые. */
int fvm_movie_raster_has_shelf(const FVM_MovieRaster *);
FVM_Result fvm_movie_raster_draw_shelf(FVM_MovieRaster *);
int fvm_movie_raster_adopt_shelf(FVM_MovieRaster *, FVM_MovieRaster *, FVM_RasterSurface *, int edges[4]);

/* EN: One swept circular tip in surface pixels. / RU: Проход круглой кисти в пикселях растра. */
typedef struct FVM_StrokeSegment
{
    double x0; /* Center at the previous sample. */
    double y0; /* Center at the previous sample. */
    double x1; /* Center at the new sample. */
    double y1; /* Center at the new sample. */
} FVM_StrokeSegment;

typedef struct FVM_MovieInk FVM_MovieInk; /* Private coverage and frozen underpaint. */

/* EN: Apply a batch to an exclusive desktop recording and write only the clipped
 * output rectangle. The caller owns *ink and resets it after a fence or failure.
 * RU: Нанести порцию на эксклюзивную запись стола и записать только видимый
 * прямоугольник. Владелец *ink сбрасывает его при смене сцены или ошибке. */
int fvm_movie_raster_ink(FVM_MovieRaster *, const FVM_DesktopDamage *, FVM_MovieInk **,
    unsigned long stroke, unsigned long rgb, double radius, const FVM_StrokeSegment *, unsigned count,
    FVM_RasterSurface *, const int rect[4]);

/* EN: Release private stroke coverage. / RU: Освободить покрытие мазка. */
void fvm_movie_raster_ink_destroy(FVM_MovieInk *);

/* EN: Attach the unchanged stack to a copied pane recording at a validated index.
 * RU: Присоединить неизменившийся стек к копии панели по проверенному индексу. */
int fvm_movie_raster_overlay_at(FVM_MovieRaster *, const FVM_MovieRaster *,
    const FVM_DesktopDamage *, int replace);

/* EN: Retain unchanged tiles while overlay owns either a transient child or
 * the complete paneKey subtree at the same bounds. Call once on the owner
 * before queue submission. Zero means no compatible full cache exists.
 * RU: Удержать неизменившиеся плитки. Overlay содержит временный дочерний клип
 * или всё поддерево paneKey в тех же границах. Вызывать у владельца до передачи
 * потоку. Ноль означает, что полный совместимый кэш недоступен. */
int fvm_movie_raster_overlay_backdrop(FVM_MovieRaster *overlay, const FVM_MovieRaster *base,
    unsigned paneKey, int replace);

/* EN: Draw the desktop and retain reusable pane tiles inside its owned recording.
 * RU: Отрисовать desktop и сохранить переиспользуемые растры панелей в записи. */
FVM_Result fvm_movie_raster_draw_desktop(FVM_MovieRaster *, FVM_RasterSurface *);

/* EN: Draw one admitted overlay over the caller's previous, matching desktop
 * pixels. The worker exclusively owns the recording and surface for this call.
 * Return INVALID_ARGUMENT if the recording is not an overlay or bounds differ.
 * RU: Нарисовать допущенное обновление поверх совпадающего предыдущего кадра.
 * На время вызова растр и запись принадлежат рабочему потоку.
 * Вернуть INVALID_ARGUMENT без совместимого обновления или при иных размерах. */
FVM_Result fvm_movie_raster_patch_desktop(FVM_MovieRaster *, FVM_RasterSurface *);

/* EN: Patch only the nonempty half-open rect [left, top, right, bottom] within the surface.
 * NULL selects the full visible pane. Other pixels remain in the cached tile.
 * RU: Обновить непустой полуоткрытый прямоугольник [left, top, right, bottom] внутри растра.
 * NULL выбирает видимую панель целиком. Другие пиксели остаются в плитке. */
FVM_Result fvm_movie_raster_patch_desktop_rect(FVM_MovieRaster *, FVM_RasterSurface *, const int rect[4]);


/* EN: Report whether the completed pane replay retained a matching immutable bitmap.
 * RU: Сообщить, использовала ли завершённая отрисовка панели точный готовый битмап. */
int fvm_movie_raster_patch_reused_bitmap(const FVM_MovieRaster *job);

#ifdef __cplusplus
}
#endif
#endif
