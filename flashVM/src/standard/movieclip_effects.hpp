/* Copyright (c) 2026 bhgv
 * EN: Connect authored display effects to MovieClip state and detached raster replay.
 * RU: Подключение авторских эффектов к состоянию MovieClip и независимой отрисовке.
 */
#ifndef FVM_MOVIECLIP_EFFECTS_HPP
#define FVM_MOVIECLIP_EFFECTS_HPP /* Guard MovieClip effect projection. */
#include "../render/movie_raster.hpp"
#include "flashvm/value.h"


/* [GC:] EN: Bind Flash 8 blendMode to a staged display prototype.
 * RU: Добавить свойство blendMode Flash 8 в подготовленный прототип объекта сцены. */
void fvm_movieclip_bind_blend_mode(FVM_Object *prototype);

/* EN: Return the canonical name for a valid renderer selector.
 * RU: Вернуть каноническое имя допустимого режима отрисовщика. */
const char *fvm_movieclip_blend_name(unsigned int mode);

/* EN: Resolve an exact string value to its renderer selector, or zero.
 * RU: Найти режим отрисовщика по точному значению строки либо вернуть ноль. */
unsigned int fvm_movieclip_blend_selector(const FVM_Value &value);

/* [GC:] EN: Read or set the blend selector on the clip's owner thread.
 * RU: Прочитать или установить режим смешивания в потоке владельца клипа. */
FVM_Result fvm_movieclip_read_blend(FVM_Object &clip, FVM_Value &out);
FVM_Result fvm_movieclip_write_blend(FVM_Object &clip, unsigned int mode);


/* EN: Identify a native effect accessor for transfer. / RU: Определить обработчик эффекта при переносе. */
unsigned long fvm_movie_effect_callback_id(FVM_NativeFunction);


/* EN: Restore an effect accessor from its ID. / RU: Восстановить обработчик эффекта по ID. */
FVM_NativeFunction fvm_movie_effect_callback_from_id(unsigned long);


/* [GC:] EN: Copy present placement fields to the child state. A null filter list and
 * the normal blend selector clear earlier effects on the same live instance.
 * RU: Скопировать заданные поля в состояние клипа. Пустой список и нормальное
 * смешивание снимают ранее заданные эффекты с того же экземпляра. */
FVM_Result fvm_movieclip_apply_effects(FVM_Object *state, FVM_Object *placement);


/* EN: Replay an owner-local temporary recording using the shared execution
 * work counter for uncached shader samples. No VM pointer is stored in the job.
 * RU: Воспроизвести временную запись владельца с общим счётчиком работы
 * для отсчётов шейдера вне кэша. Указатель VM в запись не помещается. */
FVM_Result fvm_movieclip_composite_owner(FVM_Context *context, FVM_MovieRaster *job,
    FVM_RasterSurface *target);


/* EN: Own a synchronous recording when an effect needs isolation. For an existing
 * detached paint job append the layer there and leave its lifetime with the owner.
 * RU: Владеть синхронной записью для отдельного слоя или добавить слой к записи владельца. */
class FVM_MovieEffectLayer
{
    FVM_MovieRaster *owned_; /* Temporary owner only for synchronous effects. */
    FVM_MovieEffectLayer(const FVM_MovieEffectLayer &);
    FVM_MovieEffectLayer &operator=(const FVM_MovieEffectLayer &);

  public:

    /* EN: Prepare an inactive scope. / RU: Подготовить пустую область. */
    FVM_MovieEffectLayer() : owned_(0)
    {
    }

    /* EN: Retire any owned detached job. / RU: Освободить собственную запись. */
    ~FVM_MovieEffectLayer();

    /* EN: Select the recording that will receive the clip's paints.
     * Drag requests a transient cache without changing script properties.
     * With unsupported sink modes no paint has been published for this clip.
     * RU: Выбрать запись для команд отрисовки клипа. При неподдержанном
     * направлении вывода команды этого клипа ещё не переданы. Drag включает
     * временный кэш без изменения свойств для скрипта. */
    FVM_Result begin(FVM_Object *state, FVM_RasterSurface *target, bool incompatible, FVM_MovieRaster *&recording,
        const FVM_Affine *viewport, bool drag = false);

    /* EN: Composite the synchronous job after a complete capture.
     * RU: Наложить синхронную запись после полного сбора команд. */
    FVM_Result finish(FVM_Context *context, FVM_RasterSurface *target);
};
#endif
