/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish a stable prefix of heap or string descriptors without copying it.
 * RU: Публиковать неизменяемый префикс записей кучи или строк без копирования.
 */
#ifndef FVM_GC_STRING_PAGES_HPP
#define FVM_GC_STRING_PAGES_HPP /* Shared descriptor storage, independent of string bytes. */

#include "string_ranges.hpp"
#include <stddef.h>

struct FVM_GCDescriptorPage;
struct FVM_ContextString;
struct FVM_Object;


/* [GC:] EN: Keep an append-only descriptor view. Copies retain only the last
 * page, which owns its predecessors. The captured size bounds worker reads.
 * RU: Хранить дописываемый список записей. Копия удерживает только последнюю
 * страницу, которая владеет предыдущими. Снимок ограничивает чтение размером. */
class FVM_GCDescriptorPages
{
    FVM_GCDescriptorPage *last_; /* Last retained page, or null when empty. */
    size_t size_;           /* Visible descriptors, or SIZE_MAX if the mirror is unavailable. */

    /* EN/RU: Use the copy constructor and swap. / Использовать конструктор копии и swap. */
    FVM_GCDescriptorPages &operator=(const FVM_GCDescriptorPages &);

public:
    /* [GC:] EN: Start an empty view. / RU: Создать пустой список. */
    FVM_GCDescriptorPages();

    /* [GC:] EN: Retain the immutable prefix of source in constant time.
     * RU: Удержать неизменяемый префикс source за постоянное время. */
    FVM_GCDescriptorPages(const FVM_GCDescriptorPages &source);

    /* [GC:] EN: Retain the first count descriptors of source. Use an empty
     * view if source has no mirror. The writer may branch from a partial page.
     * RU: Удержать первые count записей source. Если списка нет, создать
     * пустой. Владелец может продолжить список с неполной страницы. */
    FVM_GCDescriptorPages(const FVM_GCDescriptorPages &source, size_t count);

    /* [GC:] EN: Release the page reference. Buffers belong to the arena.
     * RU: Отпустить ссылку на страницу. Буферы принадлежат арене. */
    ~FVM_GCDescriptorPages();

    /* [GC:] EN: Exchange owned views without releasing storage.
     * RU: Обменяться списками без освобождения памяти. */
    void swap(FVM_GCDescriptorPages &other);

    /* [GC:] EN: Append an opaque address and its identity or length on the
     * writer. On allocation failure, disable the mirror without changing the owner.
     * RU: Дописать непрозрачный адрес и его номер или длину в потоке записи.
     * При нехватке памяти отключить зеркало без изменений у владельца. */
    void append(void *address, size_t value);

    /* [GC:] EN: Report the fixed prefix length, or SIZE_MAX if unavailable.
     * RU: Вернуть длину префикса или SIZE_MAX, если список недоступен. */
    size_t size() const { return size_; }

    /* [GC:] EN: Fill ranges relative to origin, and optional descriptors for
     * an exact pass. The caller retains the view and handles allocation failure.
     * RU: Заполнить диапазоны относительно origin и, для точной сборки,
     * описания буферов. Вызывающий удерживает снимок и обрабатывает отказ. */
    void materialize(size_t origin, FVM_StringGCRanges &ranges,
                     fvm_detail::vector<FVM_ContextString> *descriptors) const;
    /* [GC:] EN: Build worker tables of opaque object handles and optional sparse identities.
     * RU: Построить таблицы непрозрачных указателей и при необходимости разреженных номеров. */
    void materialize_heap(fvm_detail::vector<FVM_Object *> &heap, fvm_detail::vector<size_t> *identities) const;
};

typedef FVM_GCDescriptorPages FVM_GCStringPages; /* Records of arena buffer addresses and lengths. */
typedef FVM_GCDescriptorPages FVM_GCHeapPages;   /* Records of heap object addresses and identities. */
#endif
