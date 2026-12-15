/* Copyright (c) 2026 bhgv
 * EN: Share scoped VFS sources between native loaders.
 * RU: Общие источники VFS для нативных загрузчиков.
 */
#ifndef FVM_AVM2_LOADER_SOURCE_HPP
#define FVM_AVM2_LOADER_SOURCE_HPP
#include "byte_array.hpp"
#include "../details/string.hpp"
#include "flashvm/swf.h"
#include <cstring>

namespace fvm_avm2
{
/* EN: Hold the source and end any VFS lease after import on the same thread.
 * RU: Удерживать источник и завершить заимствование VFS после импорта в том же потоке. */
class LoadSource
{
  public:
    FVM_SWFLibrarySource value;   /* Counted bytes and path used by the importer. */
    fvm_detail::string location; /* Owned import base for a memory load. */


    /* EN: Start with no bytes or cleanup hook. RU: Начать без байтов и обработчика завершения. */
    LoadSource()
    {
        std::memset(&value, 0, sizeof(value));
    }


    /* EN: Release the provider's source once. RU: Один раз завершить заимствование. */
    ~LoadSource()
    {
        if (value.release)
        {
            value.release(value.release_userdata);
        }
    }
};


/* EN: Resolve the movie base and validate a counted VFS reference. On success
 * both output strings belong to the caller. RU: Найти базовый путь фильма и
 * проверить путь VFS с заданной длиной. При успехе обе строки принадлежат вызывающему. */
FVM_Result load_reference(FVM_Object *domain, const FVM_Value &url, fvm_detail::string &base,
                          fvm_detail::string &reference);


/* [GC:] EN: Open url relative to domain or borrow memory; source owns the VFS lease.
 * RU: Открыть url относительно domain либо заимствовать memory; source завершит аренду VFS. */
FVM_Result read_source(FVM_Object *domain, const FVM_Value &url, const ByteArray *memory, LoadSource &source,
                       bool allow_empty = false);
}
#endif
