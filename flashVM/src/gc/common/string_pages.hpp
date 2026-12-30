/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish a stable prefix of string descriptors without copying it.
 * RU: Публиковать неизменяемый префикс описаний строк без копирования.
 */
#ifndef FVM_GC_STRING_PAGES_HPP
#define FVM_GC_STRING_PAGES_HPP /* Shared descriptor storage, independent of string bytes. */

#include "string_ranges.hpp"
#include <stddef.h>

struct FVM_GCStringPage;
struct FVM_ContextString;


/* [GC:] EN: Keep an append-only descriptor view. Copies retain only the last
 * page, which owns its predecessors. The captured size bounds worker reads.
 * RU: Хранить дописываемый список записей. Копия удерживает только последнюю
 * страницу, которая владеет предыдущими. Снимок ограничивает чтение размером. */
class FVM_GCStringPages
{
    FVM_GCStringPage *last_; /* Last retained page, or null when empty. */
    size_t size_;           /* Visible descriptors, or SIZE_MAX if the mirror is unavailable. */

    /* EN/RU: Use the copy constructor and swap. / Использовать конструктор копии и swap. */
    FVM_GCStringPages &operator=(const FVM_GCStringPages &);

public:
    /* [GC:] EN: Start an empty view. / RU: Создать пустой список. */
    FVM_GCStringPages();

    /* [GC:] EN: Retain the immutable prefix of source in constant time.
     * RU: Удержать неизменяемый префикс source за постоянное время. */
    FVM_GCStringPages(const FVM_GCStringPages &source);

    /* [GC:] EN: Retain the first count descriptors of source. Use an empty
     * view if source has no mirror. The writer may branch from a partial page.
     * RU: Удержать первые count записей source. Если списка нет, создать
     * пустой. Владелец может продолжить список с неполной страницы. */
    FVM_GCStringPages(const FVM_GCStringPages &source, size_t count);

    /* [GC:] EN: Release the page reference. Buffers belong to the arena.
     * RU: Отпустить ссылку на страницу. Буферы принадлежат арене. */
    ~FVM_GCStringPages();

    /* [GC:] EN: Exchange owned views without releasing storage.
     * RU: Обменяться списками без освобождения памяти. */
    void swap(FVM_GCStringPages &other);

    /* [GC:] EN: Append data and length on the writer. Disable the optional
     * mirror on allocation failure, leaving the owning arena untouched.
     * RU: Дописать data и length в потоке записи. При нехватке памяти
     * отключить вспомогательный список, сохранив арену. */
    void append(char *data, size_t length);

    /* [GC:] EN: Report the fixed prefix length, or SIZE_MAX if unavailable.
     * RU: Вернуть длину префикса или SIZE_MAX, если список недоступен. */
    size_t size() const { return size_; }

    /* [GC:] EN: Fill ranges relative to origin, and optional descriptors for
     * an exact pass. The caller retains the view and handles allocation failure.
     * RU: Заполнить диапазоны относительно origin и, для точной сборки,
     * описания буферов. Вызывающий удерживает снимок и обрабатывает отказ. */
    void materialize(size_t origin, FVM_StringGCRanges &ranges,
                     fvm_detail::vector<FVM_ContextString> *descriptors) const;
};
#endif
