/* Copyright (c) 2026 bhgv
 * [GC:] EN: Traverse immutable reference pages while the owner writes a new version.
 * RU: Обходить неизменяемые страницы ссылок, пока владелец пишет новую версию.
 */
#include "reference_pages.hpp"
#include "edges.hpp"
#include <new>
#if defined(_MSC_VER)
#include <windows.h>
#endif

#define FVM_GC_REFERENCE_PAGE_BITS 4U                   /* One radix level and the cell index. */
#define FVM_GC_REFERENCE_PAGE_SIZE (1U << FVM_GC_REFERENCE_PAGE_BITS) /* Cells or child pointers. */
#define FVM_GC_REFERENCE_PAGE_MASK (FVM_GC_REFERENCE_PAGE_SIZE - 1U) /* Isolate a radix digit. */

#if defined(_MSC_VER) || defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4)
#define FVM_GC_ATOMIC_REFERENCE_PAGES 1 /* Four-byte atomic reference counts are available. */
#endif


/* [GC:] EN: One radix node. The traversal's shift determines which array is active.
 * RU: Один узел дерева. Сдвиг при обходе определяет используемый массив. */
struct FVM_GCReferencePage
{
#if defined(_MSC_VER)
    volatile LONG references; /* Number of owned incoming references. */
#else
    volatile int references;  /* Number of owned incoming references. */
#endif
    union
    {
        FVM_GCReferencePage *children[FVM_GC_REFERENCE_PAGE_SIZE]; /* References owned by a branch. */
        FVM_GCReferences entries[FVM_GC_REFERENCE_PAGE_SIZE];    /* Managed address triples in a leaf. */
    };
};


namespace
{


/* [GC:] EN: Whether this build can share pages with a tracing thread.
 * RU: Может ли сборка делить страницы с рабочим потоком. */
bool available()
{
#ifdef FVM_GC_ATOMIC_REFERENCE_PAGES
    return true;
#else
    return false;
#endif
}


/* [GC:] EN: Add a reference to an already retained page, if any.
 * RU: Удержать уже доступную страницу, если она существует. */
void retain(FVM_GCReferencePage *page)
{
    if (page)
    {
#if defined(_MSC_VER)
        InterlockedIncrement(&page->references);
#elif defined(FVM_GC_ATOMIC_REFERENCE_PAGES)
        __sync_add_and_fetch(&page->references, 1);
#endif
    }
}


/* [GC:] EN: Drop an incoming reference and any exclusively owned children.
 * RU: Отпустить входную ссылку и принадлежащие только ей дочерние страницы. */
void release(FVM_GCReferencePage *page, unsigned int shift)
{
    if (!page)
    {
        return;
    }
#if defined(_MSC_VER)
    if (InterlockedDecrement(&page->references))
#elif defined(FVM_GC_ATOMIC_REFERENCE_PAGES)
    if (__sync_sub_and_fetch(&page->references, 1))
#else
    if (page->references)
#endif
    {
        return;
    }
    if (shift)
    {
        for (size_t i = 0; i < FVM_GC_REFERENCE_PAGE_SIZE; ++i)
        {
            release(page->children[i], shift - FVM_GC_REFERENCE_PAGE_BITS);
        }
    }
    delete page;
}


/* [GC:] EN: Check exclusive ownership before writing page data. The atomic
 * load also observes completion of any worker that dropped its last view.
 * RU: Проверить исключительное владение страницей перед записью. Атомарное
 * чтение учитывает завершение потока, отпустившего последнюю копию. */
bool exclusive(FVM_GCReferencePage *page)
{
#if defined(_MSC_VER)
    return InterlockedCompareExchange(&page->references, 0, 0) == 1;
#elif defined(FVM_GC_ATOMIC_REFERENCE_PAGES) && defined(__ATOMIC_ACQUIRE)
    return __atomic_load_n(&page->references, __ATOMIC_ACQUIRE) == 1;
#elif defined(FVM_GC_ATOMIC_REFERENCE_PAGES)
    return __sync_add_and_fetch(&page->references, 0) == 1;
#else
    return page->references == 1;
#endif
}


/* [GC:] EN: Make an owner-writable branch or leaf, preserving its old contents.
 * RU: Подготовить изменяемый узел или лист с прежним содержимым. */
void make_writable(FVM_GCReferencePage *&page, unsigned int shift)
{
    if (page && exclusive(page))
    {
        return;
    }
    FVM_GCReferencePage *copy = new FVM_GCReferencePage;
    copy->references = 1;
    const FVM_GCReferences empty = {0, 0, 0};
    for (size_t i = 0; i < FVM_GC_REFERENCE_PAGE_SIZE; ++i)
    {
        if (shift)
        {
            copy->children[i] = page ? page->children[i] : 0;
            retain(copy->children[i]);
        }
        else
        {
            copy->entries[i] = page ? page->entries[i] : empty;
        }
    }
    release(page, shift);
    page = copy;
}


/* [GC:] EN: Replace slot in page, using only the radix digits beneath shift.
 * RU: Записать slot в page по цифрам дерева ниже shift. */
void write(FVM_GCReferencePage *&page, unsigned int shift, size_t slot, const FVM_GCReferences &refs)
{
    if (!page && refs.empty())
    {
        return;
    }
    const size_t digit = (slot >> shift) & FVM_GC_REFERENCE_PAGE_MASK;
    make_writable(page, shift);
    if (shift)
    {
        write(page->children[digit], shift - FVM_GC_REFERENCE_PAGE_BITS, slot, refs);
    }
    else
    {
        page->entries[digit] = refs;
    }
}


/* [GC:] EN: Visit one address triple as directed by the consumer.
 * RU: Передать обработчику одну запись с адресами. */
void visit_refs(const FVM_GCReferences &refs, const FVM_GCVisitor &visitor)
{
    if (refs.object)
    {
        visitor.object(visitor.state, refs.object);
    }
    if (refs.metadata)
    {
        visitor.object(visitor.state, refs.metadata);
    }
    if (refs.text && visitor.string)
    {
        visitor.string(visitor.state, refs.text);
    }
}


/* [GC:] EN: Walk an immutable subtree of addresses through visitor.
 * RU: Обойти неизменяемое поддерево адресов через visitor. */
void visit_page(const FVM_GCReferencePage *page, unsigned int shift, const FVM_GCVisitor &visitor)
{
    if (!page)
    {
        return;
    }
    for (size_t i = 0; i < FVM_GC_REFERENCE_PAGE_SIZE; ++i)
    {
        if (shift)
        {
            visit_page(page->children[i], shift - FVM_GC_REFERENCE_PAGE_BITS, visitor);
        }
        else
        {
            visit_refs(page->entries[i], visitor);
        }
    }
}
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
FVM_GCReferencePages::FVM_GCReferencePages() : root_(0), one_(), index_(0), shift_(0), valid_(available())
{
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
FVM_GCReferencePages::FVM_GCReferencePages(const FVM_GCReferencePages &source)
    : root_(source.root_), one_(source.one_), index_(source.index_), shift_(source.shift_), valid_(source.valid_)
{
    retain(root_);
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
FVM_GCReferencePages::~FVM_GCReferencePages()
{
    release(root_, shift_);
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
FVM_GCReferencePages &FVM_GCReferencePages::operator=(const FVM_GCReferencePages &source)
{
    if (this != &source)
    {
        retain(source.root_);
        release(root_, shift_);
        root_ = source.root_;
        one_ = source.one_;
        index_ = source.index_;
        shift_ = source.shift_;
        valid_ = source.valid_;
    }
    return *this;
}


/* [GC:] EN: Add the least number of root levels needed to address slot.
 * RU: Добавить минимум уровней, достаточный для адресации slot. */
static void grow(FVM_GCReferencePage *&root, unsigned int &shift, size_t slot)
{
    for (size_t height = slot >> shift; height > FVM_GC_REFERENCE_PAGE_MASK;
         height >>= FVM_GC_REFERENCE_PAGE_BITS)
    {
        FVM_GCReferencePage *branch = 0;
        make_writable(branch, FVM_GC_REFERENCE_PAGE_BITS);
        branch->children[0] = root;
        root = branch;
        shift += FVM_GC_REFERENCE_PAGE_BITS;
    }
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
void FVM_GCReferencePages::store(size_t slot, const FVM_GCReferences &refs)
{
    if (!valid_)
    {
        return;
    }
    if (!root_ && (one_.empty() || index_ == slot))
    {
        index_ = slot;
        one_ = refs;
        return;
    }
    if (refs.empty() && (!root_ || (slot >> shift_) > FVM_GC_REFERENCE_PAGE_MASK))
    {
        return;
    }
    try
    {
        if (!root_)
        {
            grow(root_, shift_, index_);
            write(root_, shift_, index_, one_);
            const FVM_GCReferences empty = {0, 0, 0};
            one_ = empty;
        }
        grow(root_, shift_, slot);
        write(root_, shift_, slot, refs);
    }
    catch (const std::bad_alloc &)
    {
        valid_ = false;
    }
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
void FVM_GCReferencePages::clear()
{
    release(root_, shift_);
    root_ = 0;
    const FVM_GCReferences empty = {0, 0, 0};
    one_ = empty;
    index_ = 0;
    shift_ = 0;
    valid_ = available();
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
bool FVM_GCReferencePages::same_version(const FVM_GCReferencePages &other) const
{
    return valid_ && other.valid_ && root_ == other.root_ && shift_ == other.shift_ &&
        (root_ || (index_ == other.index_ && one_ == other.one_));
}


/* [GC:] EN/RU: See reference_pages.hpp. / См. reference_pages.hpp. */
void FVM_GCReferencePages::visit(const FVM_GCVisitor &visitor) const
{
    if (root_)
    {
        visit_page(root_, shift_, visitor);
    }
    else
    {
        visit_refs(one_, visitor);
    }
}
