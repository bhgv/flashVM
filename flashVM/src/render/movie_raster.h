/* Copyright (c) 2026 bhgv
 * EN: Detached movie raster work for the paired FlashVM owner and raster worker.
 * RU: Независимая задача растеризации фильма для владельца FlashVM и рабочего потока.
 */
#ifndef FVM_MOVIE_RASTER_H
#define FVM_MOVIE_RASTER_H
#include "flashvm/movieclip.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_MovieRaster FVM_MovieRaster;
typedef struct FVM_MovieDrag FVM_MovieDrag; /* Frozen layers from one displayed recording. */

#define FVM_DESKTOP_RASTER_WINDOWS (-1)  /* Contains all panes assembled from tiles. */
#define FVM_DESKTOP_RASTER_FIXED (-2)    /* Begins the fixed layer above movable panes. */
#define FVM_DESKTOP_RASTER_FLOATING (-3) /* Begins the floating layer above document panes. */
#define FVM_DESKTOP_RASTER_MAX_KEY 65535 /* Largest positive pane key accepted by the host. */

/* EN: Test whether the recording contains a movable subtree and its table boundary.
 * RU: Проверить наличие подвижного поддерева и границы его слоя. */
int fvm_movie_raster_can_drag(const FVM_MovieRaster *, unsigned key, double x, double y, double right_inset, int whole_pane);

/* EN: Rasterize frozen layers once on a worker. The caller owns a successful result.
 * The recording must outlive the result.
 * RU: Растеризовать слои один раз в потоке. Результат принадлежит вызывающему.
 * Запись должна жить дольше результата. */
FVM_Result fvm_movie_drag_prepare(const FVM_MovieRaster *, unsigned key, FVM_MovieDrag **);

/* EN: Composite an integer shift in screen pixels, omitting the pane if hidden.
 * RU: Собрать кадр со сдвигом в пикселях, опуская скрытую панель. */
FVM_Result fvm_movie_drag_draw(const FVM_MovieDrag *, int dx, int dy, int hidden, FVM_RasterSurface *);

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

/* EN: Copy painter-ordered geometry and styles from the owner heap into a new job.
 * RU: Скопировать геометрию и стили из кучи владельца в порядке рисования. */
FVM_Result fvm_movie_raster_capture(FVM_Context *, FVM_Object *, const FVM_Affine *,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **);

/* EN: Paint a detached job into a matching caller-owned raster. No VM access.
 * RU: Отрисовать независимую задачу в растр вызывающего. Не обращается к VM. */
FVM_Result fvm_movie_raster_draw(const FVM_MovieRaster *, FVM_RasterSurface *);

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

/* EN: Release the job and its captured data on either thread.
 * RU: Освободить задачу и её данные в любом из потоков. */
void fvm_movie_raster_destroy(FVM_MovieRaster *);

#ifdef __cplusplus
}
#endif
#endif
