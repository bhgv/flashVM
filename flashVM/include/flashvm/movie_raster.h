/* Copyright (c) 2026 bhgv
 * EN: Public C ABI for detached scene raster capture and polled replay.
 * RU: Публичный C ABI для независимой записи сцены и вывода с опросом.
 */
#ifndef FVM_PUBLIC_MOVIE_RASTER_H
#define FVM_PUBLIC_MOVIE_RASTER_H
#include "flashvm/movieclip.h"
#include "flashvm/pbj_grid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Opaque detached recording. / RU: Непрозрачная независимая запись. */
typedef struct FVM_MovieRaster FVM_MovieRaster;

/* EN: Copy painter-ordered geometry and styles from the owner heap into a new job.
 * RU: Скопировать геометрию и стили из кучи владельца в порядке рисования. */
FVM_API FVM_Result fvm_movie_raster_capture(FVM_Context *, FVM_Object *, const FVM_Affine *,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **);

/* EN: Paint a detached job into a matching caller-owned raster. No VM access.
 * RU: Отрисовать независимую задачу в растр вызывающего. Не обращается к VM. */
FVM_API FVM_Result fvm_movie_raster_draw(const FVM_MovieRaster *, FVM_RasterSurface *);

/* EN: Draw the detached recording with an optional callback before each
 * actual PBJ output sample. Borrow callback and data until return; no VM
 * access, no calls for cached pixels or non-PBJ paint. Do not mutate or
 * reenter the job in the callback. A non-OK callback result stops replay.
 * Caller supplies total private raster allowance; visible destination bytes
 * are published only on success and original row padding is preserved.
 * RU: Рисовать независимую запись с необязательным опросом перед каждым
 * фактическим выходным отсчётом PBJ. Callback и данные заимствуются до
 * возврата; без VM, без вызовов для кэша и других видов рисования.
 * Не изменять и не вызывать запись повторно в callback. Отказ останавливает
 * вывод. Вызывающий задаёт общий предел частных растров; видимые байты
 * назначения публикуются лишь при успехе, заполнение строк сохраняется. */
FVM_API FVM_Result fvm_movie_raster_draw_shader_poll(const FVM_MovieRaster *job, FVM_RasterSurface *surface,
    size_t scratch_limit, FVM_PbjGridPoll poll, void *opaque);



/* EN: Before actual sample completed of total, report the static number of
 * decoded operations in the current plan (including skipped branch arms).
 * Return OK or the exact refusal code. Counts restart for each shader.
 * RU: Перед фактическим отсчётом completed из total сообщить статическое
 * число декодированных команд плана (включая пропущенные ветви).
 * Вернуть OK либо точный отказ. Счётчики начинаются заново у каждого шейдера. */
typedef FVM_Result (*FVM_MovieRasterShaderSamplePoll)(void *opaque,
    size_t completed, size_t total, size_t operations);


/* EN: Same atomic frame contract as draw_shader_poll, with independent
 * optional preparation and sample-work callbacks sharing borrowed opaque.
 * Preparation uses PBJ pass domains; no calls on a completed cache hit.
 * Both callbacks null still stages the full frame. Refusal at either
 * stage leaves all caller destination bytes unchanged. No VM access.
 * RU: Тот же атомарный контракт кадра, что draw_shader_poll, с независимыми
 * необязательными callback подготовки и отсчёта/работы, общий opaque
 * заимствован. Подготовка использует проходы PBJ; готовый кэш без опроса.
 * Оба callback NULL всё равно создают частный кадр. Отказ любой стадии
 * сохраняет все байты назначения. Без доступа к VM. */
FVM_API FVM_Result fvm_movie_raster_draw_shader_work_poll(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_PbjPreparePoll prepare,
    FVM_MovieRasterShaderSamplePoll sample, void *opaque);


/* EN: Release the job and its captured data on either thread.
 * RU: Освободить задачу и её данные в любом из потоков. */
FVM_API void fvm_movie_raster_destroy(FVM_MovieRaster *);

#ifdef __cplusplus
}
#endif
#endif
