/* Copyright (c) 2026 bhgv
 * EN: Internal append operations for native movie raster recordings.
 * RU: Внутренние операции построения записи для растеризации фильма.
 */
#ifndef FVM_MOVIE_RASTER_HPP
#define FVM_MOVIE_RASTER_HPP
#include "movie_raster.h"
#include "display_effects.hpp"
#include "quality_internal.hpp"
#include "flashvm/standard_text.h"
#include "flashvm/projective_paint.h"

struct FVM_DeferredRaster;
struct FVM_RasterCache;

FVM_DeferredRaster *fvm_deferred_raster_create(FVM_MovieRaster *, unsigned width, unsigned height);
void fvm_deferred_raster_retain(FVM_DeferredRaster *);
void fvm_deferred_raster_release(FVM_DeferredRaster *);
FVM_Result fvm_deferred_raster_surface(FVM_DeferredRaster *, FVM_RasterSurface *);

/* EN: Record a subtree's painter range and screen tile extent.
 * RU: Записать диапазон команд поддерева и размеры его экранной области. */
size_t fvm_movie_raster_count(const FVM_MovieRaster *);
/* EN: Borrow immutable recording dimensions. / RU: Получить размеры записи. */
bool fvm_movie_raster_extent(const FVM_MovieRaster *, unsigned int &width, unsigned int &height);
void fvm_movie_raster_mark(FVM_MovieRaster *, int key, size_t first, const FVM_Affine &, double width, double height, double header);


/* EN: The visual inputs needed to identify the same marked pane in a later capture.
 * RU: Параметры, определяющие ту же панель в новой записи. */
struct FVM_DesktopPaneStamp
{
    unsigned long identity; /* Stable identity of the native display object. */
    unsigned long revision; /* Fixed widget content revision, or zero for ordinary panes. */
    unsigned quality;       /* Stage raster policy for this capture. */
    bool retain_pixels;     /* Admit complete bitmaps keyed by their exact detached paints. */
    double multiply[4];    /* Effective inherited RGBA multipliers. */
    double add[4];         /* Effective inherited RGBA offsets. */
};


/* EN: Borrow the host's certification during owner traversal only.
 * RU: Заимствовать подтверждение владельца только на время обхода. */
void fvm_movie_raster_capture_policy(FVM_MovieRaster *, const FVM_DesktopCapture *);
bool fvm_movie_raster_tracks_pane(const FVM_MovieRaster *);


/* EN: Attach the shared bitmap cache once on the recording owner before submission.
 * RU: Закрепить общий кэш битмапов у владельца записи перед отправкой в рабочий поток. */
void fvm_movie_raster_pane_cache(FVM_MovieRaster *, FVM_RasterCache *);


/* EN: Check whether a capture that skipped subtrees can use independent panes.
 * RU: Проверить пригодность записи с пропусками поддеревьев для независимой композиции. */
bool fvm_movie_raster_retained_compatible(const FVM_MovieRaster *);


/* EN: Try a frozen pane before visiting children; on a miss leave job unchanged.
 * RU: Проверить готовую панель до обхода детей; при промахе запись не менять. */
bool fvm_movie_raster_retain_pane(FVM_MovieRaster *, int key, const FVM_Affine &,
    double width, double height, double header, const FVM_DesktopPaneStamp &);
void fvm_movie_raster_mark_pane(FVM_MovieRaster *, int key, size_t first, const FVM_Affine &,
    double width, double height, double header, const FVM_DesktopPaneStamp &);

/* EN: Owner-certified, rectangular widget with an opaque backdrop.
 * RU: Прямоугольный виджет с непрозрачным фоном, подтверждённый владельцем. */
struct FVM_OpaqueCropStamp
{
    unsigned long identity, revision; /* Stable clip identity and completed paint generation. */
    unsigned quality;                /* Raster quality inherited from the stage. */
    double scale_x, scale_y;           /* Positive affine scales for the widget. */
    FVM_PathBounds box;                /* Exact device-space crop. */
};

/* EN: Reuse completed opaque pixels before capture, or seed from the recorded crop after a miss.
 * RU: Удержать непрозрачный растр до записи либо подготовить кэш из записанной области. */
bool fvm_movie_raster_retain_crop(FVM_MovieRaster *, FVM_RasterCache *, const FVM_OpaqueCropStamp &);
void fvm_movie_raster_cache_crop(FVM_MovieRaster *, size_t first, FVM_RasterCache *, const FVM_OpaqueCropStamp &);

FVM_MovieRaster *fvm_movie_raster_create(unsigned width, unsigned height, FVM_RasterColor background);
/* EN: Own a mask layer in the parent recording. A silhouette uses geometry and
 * an alpha mask keeps the paint alpha and effects.
 * The group borrows the parent's mask records. out is valid while parent lives.
 * RU: Добавить маску в родительскую запись. Контурная маска использует геометрию,
 * альфа-маска сохраняет прозрачность и эффекты. Группа заимствует маски родителя.
 * out действителен до освобождения родителя. */
FVM_Result fvm_movie_raster_mask(FVM_MovieRaster *parent, FVM_MovieRaster **out, bool silhouette = true);
FVM_Result fvm_movie_raster_masked(FVM_MovieRaster *parent, FVM_MovieRaster *const *masks, size_t count,
    FVM_MovieRaster **out);


/* EN: Apply a silhouette within its device-space bounding region only.
 * RU: Применить контур лишь в его прямоугольнике экранных координат. */
FVM_Result fvm_movie_raster_masked_region(FVM_MovieRaster *parent, FVM_MovieRaster *mask,
    const FVM_PathBounds &bounds, FVM_MovieRaster **out);


/* EN: Add a display layer and move filters into it on success, or keep the owner for a silhouette.
 * RU: Добавить слой и передать ему фильтры при успехе, либо оставить запись родителя для маски. */
FVM_Result fvm_movie_raster_effect(FVM_MovieRaster *owner, unsigned blend,
    fvm_detail::vector<FVM_DisplayFilter> &filters, FVM_MovieRaster **out, FVM_RasterCache *cache, bool cache_only);


/* EN: Return the remaining copied-command budget. / RU: Вернуть оставшийся лимит записи команд. */
size_t fvm_movie_raster_available(const FVM_MovieRaster *);


/* EN: Overlay a recording without clearing a validated target; may throw on allocation failure.
 * RU: Наложить запись на проверенный растр без очистки. Ошибка выделения может бросить исключение. */
FVM_Result fvm_movie_raster_composite(const FVM_MovieRaster *job, FVM_RasterSurface *target,
    FVM_RasterShaderPoll *poll = 0);

FVM_Result fvm_movie_raster_path(FVM_MovieRaster *, const FVM_Path *, FVM_RasterColor,
    double width, int even_odd, bool antialias, FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
    unsigned join = FVM_STROKE_JOIN_ROUND, double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);
FVM_Result fvm_movie_raster_bitmap(FVM_MovieRaster *, const FVM_Path *, const FVM_BitmapPaint *,
    double width, int even_odd, bool antialias, FVM_StrokeCaps cap, unsigned join, FVM_DeferredRaster *deferred = 0,
    double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT, const FVM_ProjectivePaintMap *projection = 0);
FVM_Result fvm_movie_raster_gradient(FVM_MovieRaster *, const FVM_Path *, const FVM_Gradient *,
    double width, int even_odd, unsigned spread, unsigned interpolation, double focal,
    bool antialias, FVM_StrokeCaps cap, unsigned join, double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT,
    const FVM_ProjectivePaintMap *projection = 0);
FVM_Result fvm_movie_raster_text(FVM_MovieRaster *, const FVM_Path *, const FVM_Affine &,
    const FVM_TextFieldScrollInfo &, FVM_RasterColor, bool antialias, unsigned long memory_limit,
    FVM_RasterCache *row_cache = 0, const fvm_detail::vector<size_t> *row_ends = 0, FVM_RasterCache *halo = 0);


#ifdef FVM_HAS_AGG
/* EN: Paint retained coverage of disjoint rows, or return NOT_FOUND before drawing.
 * A target without pixels warms the cache for the supplied raster dimensions.
 * RU: Нарисовать покрытие непересекающихся строк либо вернуть NOT_FOUND до вывода.
 * Цель без пикселей заполняет кэш для заданных размеров растера. */
FVM_Result fvm_paint_text_rows(FVM_RasterCache *, const fvm_detail::vector<size_t> &,
    const FVM_Path *, const FVM_Affine &, const FVM_TextFieldScrollInfo &,
    FVM_RasterColor, bool antialias, unsigned long memory_limit, FVM_RasterSurface *, bool parallel,
    FVM_RasterCache *halo = 0);
#endif
FVM_Result fvm_paint_text_tile(bool antialias, unsigned long memory_limit, const FVM_Path *,
    const FVM_Affine &, const FVM_TextFieldScrollInfo &, FVM_RasterColor, FVM_RasterSurface *);
#endif
