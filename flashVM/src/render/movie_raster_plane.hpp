/* Copyright (c) 2026 bhgv
 * EN: Share frozen pixels between otherwise independent desktop recordings.
 * RU: Разделять готовые пиксели между независимыми записями desktop.
 */
#ifndef FVM_MOVIE_RASTER_PLANE_HPP
#define FVM_MOVIE_RASTER_PLANE_HPP
#include "flashvm/raster.h"
#include "../../ports/channel_sync.h"
#include <cstdlib>
#include <cstring>
#include <new>


/* EN: Storage becomes read-only before another recording retains it.
 * RU: Пиксели становятся неизменяемыми до передачи в другую запись. */
struct RasterPlanePixels
{
    FVM_PortSync *lock;    /* Guards the reference count only. */
    unsigned references;  /* Number of independent plane views. */
    unsigned char *bytes; /* Owned packed RGBA pixels. */
};


/* EN: Packed raster owned by its builder, then retained by snapshot views.
 * RU: Упакованный растр сначала у сборщика, затем у удерживающих его снимков. */
class RasterPlane
{
    RasterPlanePixels *storage_; /* One reference, or null until allocated. */
    RasterPlane(const RasterPlane &);
    RasterPlane &operator=(const RasterPlane &);


    /* EN: Retire this view's reference without touching shared pixels.
     * RU: Освободить ссылку текущего вида без изменения общих пикселей. */
    void release()
    {
        if (storage_)
        {
            fvm_port_sync_lock(storage_->lock);
            const bool last = --storage_->references == 0;
            fvm_port_sync_unlock(storage_->lock);
            if (last)
            {
                fvm_port_sync_destroy(storage_->lock);
                std::free(storage_->bytes);
                delete storage_;
            }
        }
    }

  public:
    FVM_RasterSurface surface; /* Same storage and pitch for every retained view. */


    /* EN: Initialize an empty raster view. / RU: Создать пустой вид растера. */
    RasterPlane() : storage_(0)
    {
        const FVM_RasterSurface empty = {0, 0, 0, 0};
        surface = empty;
    }


    /* EN: Release the reference. / RU: Освободить ссылку на пиксели. */
    ~RasterPlane()
    {
        release();
    }


    /* EN: Replace this view with a writable zeroed RGBA plane, or throw.
     * RU: Заменить вид обнулённым доступным на запись RGBA-слоем либо бросить ошибку. */
    void allocate(unsigned width, unsigned height)
    {
        const size_t stride = (size_t)width * 4;
        RasterPlanePixels *storage = new RasterPlanePixels;
        storage->lock = fvm_port_sync_create();
        storage->references = 1;
        storage->bytes = static_cast<unsigned char *>(std::calloc(height, stride));
        if (!storage->lock || !storage->bytes)
        {
            if (storage->lock)
            {
                fvm_port_sync_destroy(storage->lock);
            }
            std::free(storage->bytes);
            delete storage;
            throw std::bad_alloc();
        }
        release();
        storage_ = storage;
        const FVM_RasterSurface allocated = {storage_->bytes, width, height, stride};
        surface = allocated;
    }


    /* EN: Borrow immutable pixels from a live source plane through a new reference.
     * RU: Удержать неизменяемые пиксели живого слоя новой ссылкой. */
    void retain(const RasterPlane &source)
    {
        RasterPlanePixels *storage = source.storage_;
        fvm_port_sync_lock(storage->lock);
        ++storage->references;
        fvm_port_sync_unlock(storage->lock);
        release();
        storage_ = storage;
        surface = source.surface;
    }


    /* EN: Make this view writable while preserving any shared snapshot.
     * The owner excludes new readers until its write completes.
     * RU: Сделать вид доступным для записи с сохранением общего снимка.
     * Владелец исключает новых читателей до конца записи. */
    void make_writable()
    {
        fvm_port_sync_lock(storage_->lock);
        const bool shared = storage_->references != 1;
        fvm_port_sync_unlock(storage_->lock);
        if (shared)
        {
            RasterPlane previous;
            previous.retain(*this);
            allocate(previous.surface.width, previous.surface.height);
            std::memcpy(surface.pixels, previous.surface.pixels, surface.stride * surface.height);
        }
    }
};
#endif
