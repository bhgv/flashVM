/* Copyright (c) 2026 bhgv
 * [GC:] EN: State of a local SharedObject entry owned by its context cache.
 * RU: Состояние записи локального SharedObject в кэше контекста.
 */
#ifndef FVM_SHARED_RECORD_HPP
#define FVM_SHARED_RECORD_HPP /* Private retained shared state. */
#include "sol.hpp"


/* [GC:] EN: Keep the cache entry's explicit instance pin and last committed content.
 * RU: Хранить закреплённый экземпляр записи и последнее сохранённое содержимое. */
struct FVM_LocalSharedObject
{
    FVM_Object *instance;          /* Borrowed object held by an explicit context root. */
    fvm_detail::string name;       /* Original SharedObject name written to the file envelope. */
    fvm_sol::Bytes committed;      /* Canonical bytes used to skip unchanged writes on close. */
    unsigned int version;          /* Source movie version for alias resolution on later writes. */
    FVM_Object *registry;          /* Independently pinned alias registry from the staged SharedObject class. */
    unsigned int encoding;         /* AMF format selected for the next snapshot. */


    /* [GC:] EN: Borrow created and classes until their cache pins are installed. Copy filename.
     * RU: Заимствовать created и classes до закрепления кэшем. Скопировать filename. */
    FVM_LocalSharedObject(FVM_Object *created, const fvm_detail::string &filename, unsigned int movie_version,
                          FVM_Object *classes, unsigned int mode)
        : instance(created), name(filename), version(movie_version), registry(classes), encoding(mode)
    {
    }
};
#endif
