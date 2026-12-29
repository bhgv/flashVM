/* Copyright (c) 2026 bhgv
 * EN: Retain a bounded set of immutable raster layers across context captures.
 * RU: Удержание ограниченного набора неизменяемых растров между записями сцены.
 */
#include "movie_raster_cache.hpp"
#include "movie_raster_plane.hpp"
#include <cstring>

#define FVM_BITMAP_CACHE_BYTES (8U * 1024U * 1024U) /* Aggregate key and RGBA budget per context. */
#define FVM_BITMAP_CACHE_ENTRIES 16U                /* Maximum retained general bitmap keys. */
#define FVM_TEXT_ROW_CACHE_ENTRIES 256U             /* Maximum retained text row keys. */


/* EN: Own one exact input key and reference immutable raster pixels.
 * RU: Владеть одним точным ключом и ссылкой на неизменяемый растр. */
struct CacheEntry
{
    fvm_detail::vector<unsigned char> key; /* Bounded, exact inputs to detached rendering. */
    RasterPlane plane;                     /* Completed source layer, with no destination baked in. */
    size_t bytes;                          /* Budget charge for the key and pixels. */
};


/* EN: Thread-safe cache shared only by the context and its outstanding recordings.
 * RU: Потокобезопасный кэш контекста и его ещё живых записей сцены. */
struct FVM_RasterCache
{
    FVM_PortSync *lock;                     /* Guards membership, reference count and hit statistics. */
    unsigned references;                   /* Owner and detached recording references. */
    CacheEntry **entries;                   /* Owned array, most recently used entry comes first. */
    unsigned capacity;                     /* Maximum active entries for this cache. */
    unsigned count;                        /* Number of active entries. */
    size_t bytes;                          /* Total retained bytes. */
    size_t limit;                          /* Configured key and RGBA limit. */
    unsigned long hits;                    /* Successful exact reuse count. */
};


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
FVM_RasterCache *fvm_raster_cache_create(unsigned long memory_limit, bool text_rows)
{
    FVM_RasterCache *cache = new (std::nothrow) FVM_RasterCache;
    if (!cache)
    {
        return 0;
    }
    cache->capacity = text_rows ? FVM_TEXT_ROW_CACHE_ENTRIES : FVM_BITMAP_CACHE_ENTRIES;
    cache->entries = new (std::nothrow) CacheEntry *[cache->capacity];
    if (!cache->entries)
    {
        delete cache;
        return 0;
    }
    cache->lock = fvm_port_sync_create();
    if (!cache->lock)
    {
        delete[] cache->entries;
        delete cache;
        return 0;
    }
    cache->references = 1;
    cache->count = 0;
    cache->bytes = 0;
    cache->limit = memory_limit && memory_limit < FVM_BITMAP_CACHE_BYTES ? memory_limit : FVM_BITMAP_CACHE_BYTES;
    cache->hits = 0;
    return cache;
}


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
void fvm_raster_cache_retain(FVM_RasterCache *cache)
{
    fvm_port_sync_lock(cache->lock);
    ++cache->references;
    fvm_port_sync_unlock(cache->lock);
}


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
void fvm_raster_cache_release(FVM_RasterCache *cache)
{
    if (!cache)
    {
        return;
    }
    fvm_port_sync_lock(cache->lock);
    const bool last = --cache->references == 0;
    fvm_port_sync_unlock(cache->lock);
    if (last)
    {
        for (unsigned index = 0; index < cache->count; ++index)
        {
            delete cache->entries[index];
        }
        fvm_port_sync_destroy(cache->lock);
        delete[] cache->entries;
        delete cache;
    }
}


/* EN: Find an exact key under the caller's lock, returning count on a miss.
 * RU: Найти точный ключ под блокировкой вызывающего или вернуть count. */
static unsigned locate(const FVM_RasterCache &cache, const fvm_detail::vector<unsigned char> &key)
{
    unsigned index = 0;
    while (index < cache.count)
    {
        const fvm_detail::vector<unsigned char> &other = cache.entries[index]->key;
        if (key.size() == other.size() && std::memcmp(key.begin(), other.begin(), key.size()) == 0)
        {
            break;
        }
        ++index;
    }
    return index;
}


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
bool fvm_raster_cache_find(FVM_RasterCache *cache, const fvm_detail::vector<unsigned char> &key, RasterPlane &plane)
{
    fvm_port_sync_lock(cache->lock);
    const unsigned index = locate(*cache, key);
    const bool found = index < cache->count;
    if (found)
    {
        CacheEntry *entry = cache->entries[index];
        for (unsigned i = index; i > 0; --i)
        {
            cache->entries[i] = cache->entries[i - 1];
        }
        cache->entries[0] = entry;
        plane.retain(entry->plane);
        ++cache->hits;
    }
    fvm_port_sync_unlock(cache->lock);
    return found;
}


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
bool fvm_raster_cache_fits(const FVM_RasterCache *cache, unsigned width, unsigned height)
{
    return cache && width && height && height <= cache->limit / 4 / width;
}


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
void fvm_raster_cache_store(FVM_RasterCache *cache, fvm_detail::vector<unsigned char> &key, const RasterPlane &plane)
{
    /* EN: The key builder reserves up to twice its occupied size.
     * RU: Построитель резервирует до двух размеров записанной части ключа. */
    const size_t bytes = sizeof(CacheEntry) + 2U * key.size() + plane.surface.stride * plane.surface.height;
    if (bytes > cache->limit)
    {
        return;
    }
    CacheEntry *entry = new (std::nothrow) CacheEntry;
    if (!entry)
    {
        return;
    }
    fvm_port_sync_lock(cache->lock);
    if (locate(*cache, key) < cache->count)
    {
        fvm_port_sync_unlock(cache->lock);
        delete entry;
        return;
    }
    while (cache->count == cache->capacity || bytes > cache->limit - cache->bytes)
    {
        CacheEntry *old = cache->entries[--cache->count];
        cache->bytes -= old->bytes;
        delete old;
    }
    entry->plane.retain(plane);
    entry->key.swap(key);
    entry->bytes = bytes;
    for (unsigned index = cache->count; index > 0; --index)
    {
        cache->entries[index] = cache->entries[index - 1];
    }
    cache->entries[0] = entry;
    ++cache->count;
    cache->bytes += bytes;
    fvm_port_sync_unlock(cache->lock);
}


/* EN/RU: See movie_raster_cache.hpp. / См. movie_raster_cache.hpp. */
unsigned long fvm_raster_cache_hits(FVM_RasterCache *cache)
{
    if (!cache)
    {
        return 0;
    }
    fvm_port_sync_lock(cache->lock);
    const unsigned long hits = cache->hits;
    fvm_port_sync_unlock(cache->lock);
    return hits;
}
