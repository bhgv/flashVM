/* FlashVM: owned BitmapData pixel storage, static-class installation and binary snapshots. */
#ifndef FVM_BITMAP_STATE_HPP
#define FVM_BITMAP_STATE_HPP /* Include guard for managed bitmap integration. */
#include "geometry_support.hpp"
#include "bitmap_skin.hpp"
#include "../render/movie_raster.hpp"
#include "../capi/preview_mesh.hpp"

#define FVM_BITMAP_MAX_EXTENT 2880U /* Maximum public BitmapData width or height in pixels. */


/* [GC:] Owned pixel allocation released by the object's internal resource destructor. */
struct FVM_BitmapState
{
    unsigned int width;                       /* Pixel width; zero after disposal. */
    unsigned int height;                      /* Pixel height; zero after disposal. */
    bool transparent;                         /* Whether alpha bytes are retained. */
    FVM_DeferredRaster *deferred; /* Native raster recording on private snapshot bitmaps. */
    bool disposed;                            /* Whether pixel operations are invalid. */
    fvm_detail::vector<unsigned char> pixels; /* Straight RGBA bytes owned independently of script strings. */
    fvm_detail::vector<FvmPreviewVertex> preview_vertices; /* Retained mesh / Сохранённая сетка. */
    fvm_detail::vector<uint32_t> preview_corner_points; /* Compact index for each corner / Индекс угла. */
    fvm_detail::vector<uint32_t> preview_first_corners; /* First corner per point / Первый угол. */
    fvm_detail::vector<FvmPreviewProjected> preview_projection; /* Reusable admission scratch / Рабочие проекции. */
    FvmBitmapSkin skin; /* Optional private pose source / Данные скелета. */
    double preview_pose[5]; /* EN: Display camera / RU: Камера показа. */
    int preview_layer;      /* EN: 0 pixels, 1 solid, 2 wire / RU: Растр, грани, рёбра. */
    bool preview_materialized; /* EN: This pose also has readable pixels / RU: Пиксели позы уже сохранены. */
    uint64_t preview_admission; /* Checked direct draw / Ревизия проверенного прямого вывода. */
    uint64_t preview_revision; /* Owner-local immutable model ticket / Номер модели владельца. */
    FVM_BitmapState *locked_picture;           /* Owned read-only picture displayed during a lock. */


    /* Initialize an invalid empty allocation before construction or restoration. */
    FVM_BitmapState() : width(0), height(0), transparent(true), deferred(0), disposed(true), preview_layer(0), preview_materialized(false), preview_admission(0), preview_revision(0), locked_picture(0)
    {
    }
    /* EN: Retire the private recording with its bitmap. / RU: Освободить запись вместе с изображением. */
    ~FVM_BitmapState()
    {
        delete locked_picture;
        fvm_deferred_raster_release(deferred);
    }

  private:
    FVM_BitmapState(const FVM_BitmapState &); /* Unique picture/recording / Уникальное владение. */
    FVM_BitmapState &operator=(const FVM_BitmapState &); /* Explicit clone only / Только явный клон. */
};


/* [GC:] Borrow only bitmap-owned native pixels during a protected native call; never retain the
 * pointer. */
FVM_BitmapState *fvm_bitmap_pixels(FVM_Object *);


/* [GC:] EN: Check whether this bitmap's native storage can be retired independently.
 * RU: Проверить возможность независимо освободить нативное хранилище изображения. */
bool fvm_bitmap_leaf_release(const FVM_Object &object);


/* EN: Borrow a renderable bitmap resource from the protected owner object.
 * RU: Заимствовать изображение для отрисовки из защищённого объекта владельца. */
FVM_BitmapState *fvm_bitmap_paint_source(FVM_Object *);


/* EN: Freeze or publish the bitmap's visible picture on its owner. Pixel methods
 * keep addressing the writable allocation. An unsuccessful lock changes nothing.
 * RU: Удержать или опубликовать видимый растр в потоке владельца. Методы пикселей
 * работают с изменяемым растром. Неудачная блокировка оставляет состояние прежним. */
FVM_Result fvm_bitmap_lock_picture(FVM_Object &bitmap, bool lock);


/* EN: Request host presentation after a pixel write unless its picture is locked.
 * RU: Запросить вывод после изменения пикселей, если видимый растр открыт. */
FVM_Result fvm_bitmap_publish_write(FVM_Object &bitmap);


/* [GC:] Copy source and optional mask pixels under a native barrier, preserving receiver ownership.
 */
FVM_Result fvm_bitmap_copy_pixels(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


/* [GC:] Copy decoded RGBA into native bitmap storage, retaining an installed trusted class when
 * available. */
FVM_Result fvm_bitmap_create_pixels(
    FVM_Context *, unsigned, unsigned, bool, const fvm_detail::vector<unsigned char> &, FVM_Value *);


/* [GC:] EN: Create one solid native BitmapData using a registered direct
 * data prototype, without executing any guest code. Failure leaves out alone.
 * Caller checks work and memory budgets. RU: Создать заполненный BitmapData
 * с прямым встроенным прототипом без кода гостя. При отказе out неизменен.
 * Бюджет памяти и работы проверяет вызывающий. */
FVM_Result fvm_bitmap_create_solid(FVM_Context *, unsigned int, unsigned int, bool, unsigned long, FVM_Value *);


/* [GC:] EN: Consume the caller's private RGBA scratch buffer for a transparent
 * bitmap without guest dispatch. On error discard the scratch and ignore out.
 * RU: Забрать временный буфер RGBA для прозрачного изображения без вызова
 * гостя. При ошибке отбросить временный буфер и не использовать out. */
FVM_Result fvm_bitmap_take_rgba(FVM_Context *, unsigned int, unsigned int,
    fvm_detail::vector<unsigned char> &, FVM_Value *);


/* EN: Transfer native commands on success to a private bitmap of the given size.
 * RU: При успехе передать команды частному изображению указанного размера. */
FVM_Result fvm_bitmap_create_deferred(FVM_Context *, unsigned, unsigned, FVM_MovieRaster *, FVM_Value *);

/* [GC:] Stage BitmapData under flash.display and retain geometry factory classes. */
FVM_Result fvm_bitmap_stage(FVM_Context *,
                            FVM_Object *,
                            FVM_Object *,
                            FVM_Object *,
                            FVM_Object *,
                            fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &);


/* Validate the staged/installed display namespace without firing user accessors. */
bool fvm_bitmap_validate(FVM_Context *, FVM_Object *);


/* Identify a native bitmap callback by a stable transport ID. */
unsigned long fvm_bitmap_callback_id(FVM_NativeFunction);


/* Restore a known native bitmap callback without global installation. */
FVM_NativeFunction fvm_bitmap_callback_from_id(unsigned long);


/* Copy canonical binary pixel state into graph-owned bytes. */
FVM_Result fvm_bitmap_snapshot(FVM_Object *, fvm_detail::string &);


/* Validate canonical dimensions, flags and exact pixel length before allocation. */
bool fvm_bitmap_snapshot_valid(const fvm_detail::string &);


/* [GC:] Attach independently allocated native pixel storage to a restored object. */
FVM_Result fvm_bitmap_restore(FVM_Object *, const fvm_detail::string &);
#endif
