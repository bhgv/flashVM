/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain immutable heap and string records across worker jobs and rollback.
 * RU: Сохранять неизменяемые записи кучи и строк для фоновых заданий и при откате.
 */
#include "string_pages.hpp"
#include "../../core/string_storage.hpp"
#include <new>
#if defined(_MSC_VER)
#include <windows.h>
#endif

#define FVM_GC_DESCRIPTOR_PAGE_ENTRIES 64U /* Descriptor slots in one allocation. */

#if defined(_MSC_VER) || defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4)
#define FVM_GC_ATOMIC_DESCRIPTOR_PAGES 1 /* Native atomic reference count is available. */
#endif


/* [GC:] EN: Slots published by a view stay immutable until the last reference.
 * RU: Записи, опубликованные в снимке, неизменяемы до освобождения страницы. */
struct FVM_GCDescriptorPage
{
    struct Entry
    {
        void *address;               /* Opaque address, never dereferenced by the worker. */
        size_t value;                /* Object identity or string length. */
    };
    Entry entries[FVM_GC_DESCRIPTOR_PAGE_ENTRIES]; /* Published entries, followed by writer-only space. */
    FVM_GCDescriptorPage *previous;       /* Owned predecessor, fixed at publication. */
    unsigned written;                /* Writer-only high water mark for rollback branching. */
#if defined(_MSC_VER)
    volatile LONG references;        /* Atomically updated page and view references. */
#else
    volatile int references;         /* Atomically updated page and view references. */
#endif
};


/* [GC:] EN: Retain an already owned page. / RU: Удержать уже доступную страницу. */
static void retain(FVM_GCDescriptorPage *page)
{
    if (page)
    {
#if defined(_MSC_VER)
        InterlockedIncrement(&page->references);
#elif defined(FVM_GC_ATOMIC_DESCRIPTOR_PAGES)
        __sync_add_and_fetch(&page->references, 1);
#endif
    }
}


/* [GC:] EN: Drop a page and any now unreferenced predecessors without recursion.
 * RU: Освободить страницу и предыдущие страницы без ссылок, без рекурсии. */
static void release(FVM_GCDescriptorPage *page)
{
    while (page)
    {
#if defined(_MSC_VER)
        if (InterlockedDecrement(&page->references))
#elif defined(FVM_GC_ATOMIC_DESCRIPTOR_PAGES)
        if (__sync_sub_and_fetch(&page->references, 1))
#else
        if (page->references)
#endif
        {
            return;
        }
        FVM_GCDescriptorPage *previous = page->previous;
        delete page;
        page = previous;
    }
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
FVM_GCDescriptorPages::FVM_GCDescriptorPages() : last_(0), size_(0)
{
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
FVM_GCDescriptorPages::FVM_GCDescriptorPages(const FVM_GCDescriptorPages &source)
    : last_(source.last_), size_(source.size_)
{
    retain(last_);
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
FVM_GCDescriptorPages::FVM_GCDescriptorPages(const FVM_GCDescriptorPages &source, size_t count)
    : last_(0), size_(0)
{
    if (!count || source.size_ == static_cast<size_t>(-1) || count > source.size_)
    {
        return;
    }
    last_ = source.last_;
    for (size_t page = (source.size_ - 1) / FVM_GC_DESCRIPTOR_PAGE_ENTRIES;
         page > (count - 1) / FVM_GC_DESCRIPTOR_PAGE_ENTRIES; --page)
    {
        last_ = last_->previous;
    }
    size_ = count;
    retain(last_);
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
FVM_GCDescriptorPages::~FVM_GCDescriptorPages()
{
    release(last_);
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
void FVM_GCDescriptorPages::swap(FVM_GCDescriptorPages &other)
{
    FVM_GCDescriptorPage *page = last_;
    const size_t count = size_;
    last_ = other.last_;
    size_ = other.size_;
    other.last_ = page;
    other.size_ = count;
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
void FVM_GCDescriptorPages::append(void *address, size_t value)
{
#if defined(FVM_GC_ATOMIC_DESCRIPTOR_PAGES)
    if (size_ == static_cast<size_t>(-1))
    {
        return;
    }
    const unsigned slot = static_cast<unsigned>(size_ % FVM_GC_DESCRIPTOR_PAGE_ENTRIES);
    if (!slot || slot < last_->written)
    {
        FVM_GCDescriptorPage *page = new (std::nothrow) FVM_GCDescriptorPage;
        if (!page)
        {
            size_ = static_cast<size_t>(-1);
            return;
        }
        page->references = 1;
        if (slot)
        {
            page->previous = last_->previous;
            retain(page->previous);
            for (unsigned i = 0; i < slot; ++i)
            {
                page->entries[i] = last_->entries[i];
            }
            release(last_);
        }
        else
        {
            page->previous = last_;
        }
        last_ = page;
    }
    last_->entries[slot].address = address;
    last_->entries[slot].value = value;
    last_->written = slot + 1;
    ++size_;
#else
    (void)address;
    (void)value;
    size_ = static_cast<size_t>(-1);
#endif
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
void FVM_GCDescriptorPages::materialize(size_t origin, FVM_StringGCRanges &ranges,
                                    fvm_detail::vector<FVM_ContextString> *descriptors) const
{
    if (size_ == static_cast<size_t>(-1))
    {
        return;
    }
    ranges.resize(size_);
    if (descriptors)
    {
        descriptors->resize(size_);
    }
    size_t end = size_;
    const FVM_GCDescriptorPage *page = last_;
    while (end)
    {
        const size_t start = (end - 1) / FVM_GC_DESCRIPTOR_PAGE_ENTRIES * FVM_GC_DESCRIPTOR_PAGE_ENTRIES;
        for (size_t i = start; i < end; ++i)
        {
            const FVM_GCDescriptorPage::Entry &entry = page->entries[i - start];
            const FVM_StringGCRange range = {
                reinterpret_cast<size_t>(entry.address) - origin, entry.value, i};
            ranges[i] = range;
            if (descriptors)
            {
                (*descriptors)[i] = FVM_ContextString(static_cast<char *>(entry.address), entry.value);
            }
        }
        end = start;
        page = page->previous;
    }
}


/* [GC:] EN/RU: See string_pages.hpp. / См. string_pages.hpp. */
void FVM_GCDescriptorPages::materialize_heap(fvm_detail::vector<FVM_Object *> &heap,
                                            fvm_detail::vector<size_t> *identities) const
{
    if (size_ == static_cast<size_t>(-1))
    {
        return;
    }
    heap.resize(size_);
    if (identities)
    {
        identities->resize(size_);
    }
    size_t end = size_;
    const FVM_GCDescriptorPage *page = last_;
    while (end)
    {
        const size_t start = (end - 1) / FVM_GC_DESCRIPTOR_PAGE_ENTRIES * FVM_GC_DESCRIPTOR_PAGE_ENTRIES;
        for (size_t i = start; i < end; ++i)
        {
            const FVM_GCDescriptorPage::Entry &entry = page->entries[i - start];
            heap[i] = static_cast<FVM_Object *>(entry.address);
            if (identities)
            {
                (*identities)[i] = entry.value;
            }
        }
        end = start;
        page = page->previous;
    }
}
