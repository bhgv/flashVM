/* Copyright (c) 2026 bhgv
 * [GC:] EN: Context-owned video plane references and shared presentation snapshots.
 * RU: Ссылки видеоплоскостей контекста и общие снимки представленных кадров.
 */
#ifndef FVM_CORE_STAGE_VIDEO_HPP
#define FVM_CORE_STAGE_VIDEO_HPP /* Internal owner-thread state / Состояние владельца. */
#include "flashvm/stage_video.h"

struct FVM_NetStreamState; /* Borrowed native decoder state / Заимствованное состояние. */


/* [GC:] EN: One copied picture per distinct attached source, not per plane.
 * RU: Одна копия кадра на отдельный поток, а не на каждую плоскость. */
struct FVM_StageVideoSource
{
    FVM_Object *object;     /* Strong root visited by both collectors / Сильный корень GC. */
    unsigned int refs;      /* Number of attached planes / Число связанных плоскостей. */
    unsigned char *pixels;  /* Owned, tightly packed RGBA8 / Собственные пиксели. */
    size_t bytes;           /* Allocated frame length / Объём кадра. */
    unsigned int width;     /* Published pixel width / Ширина кадра. */
    unsigned int height;    /* Published pixel height / Высота кадра. */
    unsigned int rotation;  /* Coded to upright / Поворот для показа. */
    FVM_Result status;      /* Last publication result / Итог последней публикации. */


    /* EN: New empty source; no allocation. / RU: Пустой источник без выделения. */
    FVM_StageVideoSource();


    /* EN: Release owned pixels only; no VM calls. / RU: Освободить пиксели без VM. */
    ~FVM_StageVideoSource();


    /* EN: Drop image and set result; retains source and refs.
     * RU: Удалить кадр с результатом result, сохранить поток и связи. */
    void clear(FVM_Result result);

  private:
    FVM_StageVideoSource(const FVM_StageVideoSource &); /* Noncopyable owner / Не копировать. */
    FVM_StageVideoSource &operator=(const FVM_StageVideoSource &); /* No shallow copy / Без копии. */
};


/* EN: One host plane references a source slot, not a second decoded image.
 * RU: Плоскость ссылается на слот источника, не на второй декодер. */
struct FVM_StageVideoPlane
{
    FVM_StageVideoPlacement placement; /* Native destination / Область показа. */
    FVM_StageVideoSampling sampling;   /* Native source crop / Область источника. */
    unsigned long revision;           /* Owner-local snapshot identity / Идентификатор. */
    int rotation;                     /* AUTO or clockwise degrees / AUTO или градусы. */
    int source;                       /* -1 means detached / -1 без источника. */


    /* EN: Start detached and hidden. / RU: Начать без источника, скрыто. */
    FVM_StageVideoPlane();
};


/* EN: Fixed owner-local tables, no global state. / RU: Таблицы только контекста. */
struct FVM_StageVideoHost
{
    FVM_StageVideoSource sources[FVM_STAGE_VIDEO_MAX_PLANES]; /* Roots and frame copies / Корни. */
    FVM_StageVideoPlane planes[FVM_STAGE_VIDEO_MAX_PLANES];   /* Destinations / Плоскости. */
    unsigned int count;                                      /* Host-configured count / Число. */
    unsigned long sequence;                                  /* Nonzero revision generator / Номер. */


    /* EN: Start with zero available planes. / RU: Начать без доступных плоскостей. */
    FVM_StageVideoHost();


    /* EN: Resolve an active plane's override against its current snapshot.
     * RU: Найти угол активной плоскости по настройке и текущему снимку. */
    int angle(unsigned int index) const;


    /* EN: Give index a new revision, skipping zero on wrap. / RU: Новый revision index. */
    void changed(unsigned int index);


    /* [GC:] EN: Detach index, freeing the snapshot/root if last; no callbacks.
     * RU: Отвязать index, освободить кадр/корень при последней связи. */
    void detach(unsigned int index);
};


/* EN: Publish the stream's current frame only at the existing presentation
 * boundary; on allocation failure drop stale output and report it via info.
 * RU: Публиковать кадр потока только на существующей границе вывода;
 * при нехватке памяти удалить прежний кадр и сообщить ошибку через info. */
void fvm_stage_video_present(FVM_Context *context, FVM_NetStreamState &stream);


/* EN: Copy an already prepared owner-thread RGBA preview to attached planes.
 * Empty input clears picture without detaching; no script or device access.
 * RU: Скопировать готовый RGBA кадр владельца в привязанные плоскости.
 * Пустой кадр очищает вывод без отвязки; без скрипта и доступа к устройству. */
void fvm_stage_video_present_picture(FVM_Context *context, FVM_Object *object,
    unsigned int width, unsigned int height, const unsigned char *pixels, size_t count,
    unsigned int rotation = 0);


/* [GC:] EN: Detach every plane referencing a revoked host source.
 * RU: Отвязать все плоскости, ссылающиеся на отозванный источник хоста. */
void fvm_stage_video_revoke_source(FVM_Context *context, FVM_Object *object);


/* EN: Hide closed/replaced stream's last frame; keep attachment. No allocation.
 * RU: Убрать кадр закрытого/заменённого потока; сохранить связь. Без выделения. */
void fvm_stage_video_clear_stream(FVM_Context *context, FVM_Object *stream);


/* [GC:] EN: Drop all old movie attachments and placements, preserve host count.
 * RU: Удалить связи и позиции старого фильма, сохранив число плоскостей хоста. */
void fvm_stage_video_reset(FVM_Context *context);
#endif
