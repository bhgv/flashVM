/* FlashVM: context-wide stage background and legacy rendering-quality policy. */
#ifndef FLASHVM_STAGE_H
#define FLASHVM_STAGE_H /* Guard for the C89 stage-background embedding API. */
#include "raster.h"
#ifdef __cplusplus
extern "C"
{
#endif
/* Classic Flash stage quality. LOW disables vector edge antialiasing; other
     * levels retain it. Bitmap downsampling differences are not yet implemented. */
typedef enum FVM_StageQuality
{
    FVM_STAGE_QUALITY_LOW = 0, /* Binary vector coverage. */
    FVM_STAGE_QUALITY_MEDIUM,  /* Antialiased vector coverage. */
    FVM_STAGE_QUALITY_HIGH,    /* Default antialiased stage rendering. */
    FVM_STAGE_QUALITY_BEST     /* Retained best preference when ToggleQuality restores quality. */
} FVM_StageQuality;


/* Classic Stage scaling policy. / Режимы масштабирования классического Stage. */
typedef enum FVM_StageScaleMode
{
    FVM_STAGE_SHOW_ALL = 0, /* Fit the entire authored frame, preserving its aspect ratio. */
    FVM_STAGE_NO_BORDER,    /* Fill the viewport uniformly, cropping when needed. */
    FVM_STAGE_EXACT_FIT,    /* Scale each axis independently to fill the viewport. */
    FVM_STAGE_NO_SCALE      /* Keep authored pixel scale even when the viewport changes. */
} FVM_StageScaleMode;

typedef struct FVM_StageLayout
{
    double x;                 /* Horizontal offset from the viewport's left edge. */
    double y;                 /* Vertical offset from the viewport's top edge. */
    double scale_x;           /* Horizontal factor from authored to viewport pixels. */
    double scale_y;           /* Vertical factor from authored to viewport pixels. */
    FVM_StageScaleMode scale_mode; /* Current policy for a renderer choosing its raster extent. */
    int show_menu;            /* Nonzero when the movie requests the default context menu. */
} FVM_StageLayout;


/* EN: Publish positive viewport dimensions in logical pixels on the owner thread. The first
 * call sets the initial size. A change in noScale synchronously notifies AS listeners.
 * RU: Задать положительный размер области в логических пикселях в потоке ВМ. Первый вызов
 * задаёт начальный размер. Изменение в noScale синхронно уведомляет слушателей AS. */
FVM_API FVM_Result fvm_stage_set_viewport(FVM_Context *, unsigned int width, unsigned int height);


/* [GC:] EN: On the idle owner thread publish independent positive finite pixel
 * density and browser zoom (default 1 each). Resize opted-in CPU planes as a
 * group before notifying Stage. A listener error does not undo publication.
 * RU: Вне исполнения гостя на потоке владельца задать независимые конечные
 * положительные плотность и масштаб браузера (по умолчанию 1). Изменить
 * размеры выбранных слоёв CPU вместе до события Stage. Ошибка слушателя
 * не отменяет публикацию. */
FVM_API FVM_Result fvm_stage_set_display_scale(FVM_Context *context, double density, double zoom);


/* EN: Read the current stage clock rate in frames per second. Owner thread only.
 * Until a SWF is loaded, return FVM_NOT_FOUND. Leave out unchanged on error.
 * RU: Прочитать текущую частоту Stage в кадрах в секунду в потоке владельца.
 * До загрузки SWF вернуть FVM_NOT_FOUND. При ошибке сохранить out. */
FVM_API FVM_Result fvm_stage_get_frame_rate(FVM_Context *, double *out);


/* EN: Compute the desktop layout for positive frame and viewport extents, in logical pixels.
 * The output owns no data. No script is called and errors leave the output unchanged.
 * RU: Вычислить размещение по положительным размерам кадра и области в логических пикселях.
 * Результат не владеет данными. Скрипт не выполняется, при ошибке результат не меняется. */
FVM_API FVM_Result fvm_stage_get_layout(FVM_Context *, unsigned int frame_width, unsigned int frame_height,
    unsigned int viewport_width, unsigned int viewport_height, FVM_StageLayout *);

/* Read context-local quality. No allocations, callbacks or ownership transfer. */
FVM_API FVM_Result fvm_stage_get_quality(FVM_Context *, FVM_StageQuality *);


/* Select a quality and reset the remembered BEST toggle preference accordingly.
     * May be called on the VM thread during execution, but not collection/destruction. */
FVM_API FVM_Result fvm_stage_set_quality(FVM_Context *, FVM_StageQuality);


/* Toggle HIGH/BEST to LOW, otherwise restore HIGH or remembered BEST.
     * The AVM1 ToggleQuality action uses this same allocation-free operation. */
FVM_API FVM_Result fvm_stage_toggle_quality(FVM_Context *);


/* Query straight-alpha RGBA color; NOT_FOUND leaves output unchanged when no color is selected.
     */
FVM_API FVM_Result fvm_stage_get_background(FVM_Context *, FVM_RasterColor *);


/* Override the background from the host, including transparency; subsequent SWF tags preserve
     * it. */
FVM_API FVM_Result fvm_stage_set_background(FVM_Context *, FVM_RasterColor);


/* Remove the override/selection so the next encountered SWF background control may select a
     * color. */
FVM_API FVM_Result fvm_stage_clear_background(FVM_Context *);


/* EN: Notify the active AVM2 Stage of an opted-in native window close request.
 * The embedding host keeps the window alive until its application acknowledges shutdown.
 * RU: Уведомить активную Stage AVM2 о запросе закрытия окна после подключения обработчика.
 * Хост удерживает окно до подтверждения завершения приложением. */
FVM_API FVM_Result fvm_stage_request_close(FVM_Context *);


/* Coalesce an explicit host redraw request, independently of ActionScript event eligibility.
     * Owner thread only; no allocation, callbacks, GC roots, rendering or timeline advancement.
     * INVALID_ARGUMENT during destruction/collection/release; existing pending state is preserved. */
FVM_API FVM_Result fvm_stage_request_update(FVM_Context *);


/* Read the pending flag into required output without clearing it. Errors preserve output.
     * Lifecycle/thread restrictions match request_update; plain integer results own no memory. */
FVM_API FVM_Result fvm_stage_get_update(FVM_Context *, int *requested);


/* Read and clear the pending flag atomically on the owner thread; errors preserve both.
     * Consume before drawing: a request made during presentation then survives for a later render.
     * A host which retries a failed presentation must request_update again. No rendering occurs here. */
FVM_API FVM_Result fvm_stage_take_update(FVM_Context *, int *requested);


/* EN: Deliver fullscreen, FP10.2+ StageVideo availability/state and AS3 render notifications
 * before a fresh stage image on the owner thread. Outside VM execution; skip cached blits.
 * RU: Доставить fullscreen, доступность/состояние StageVideo FP10.2+ и render AS3 перед новым
 * изображением сцены в потоке владельца. Вне исполнения ВМ; пропускать копии кэша. */
FVM_API FVM_Result fvm_stage_prepare_render(FVM_Context *);


/* EN: Render one complete active root frame, in background, StageVideo,
 * Stage3D, display-list order. context/clip/dst/view are borrowed; clip must
 * be the current SWF root. fallback is the color if Stage has no background.
 * Owner thread, outside VM/GC callbacks; call prepare_render separately first.
 * Invalid arguments/viewport leave dst unchanged; later layer failures may
 * leave a partial image, which the host must not present. No retained buffers.
 * RU: Нарисовать кадр активного корня: фон, StageVideo, Stage3D, display list.
 * context/clip/dst/view заимствуются; clip — текущий корень SWF. fallback —
 * цвет при отсутствии фона Stage. Поток владельца вне VM/GC callback;
 * отдельно вызвать prepare_render до кадра. Ошибочные аргументы/view не
 * меняют dst; отказ слоя может оставить неполный кадр, не показывать его.
 * Буферы не удерживаются. */
struct FVM_Affine;
FVM_API FVM_Result fvm_stage_render_frame(FVM_Context *context, FVM_Object *clip,
    FVM_RasterSurface *dst, const struct FVM_Affine *view, FVM_RasterColor fallback);
#ifdef __cplusplus
}
#endif
#endif
