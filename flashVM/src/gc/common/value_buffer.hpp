/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep packed VM values and their separately published reference versions.
 * RU: Хранить плотные значения VM и независимо публикуемые версии их ссылок.
 */
#ifndef FVM_GC_VALUE_BUFFER_HPP
#define FVM_GC_VALUE_BUFFER_HPP /* Packed owner values and GC projection. */

#include "reference_pages.hpp"
#include "../../details/vector.hpp"


/* [GC:] EN: Owner-local packed storage with explicitly tracked writes. Raw
 * managed addresses stay in the authoritative values and the page projection.
 * A worker can only borrow the pages. Mutable value references do not escape.
 * RU: Плотное хранилище владельца с явным учётом записей. Ссылки есть в
 * значениях и их страницах. Поток GC заимствует только страницы.
 * Изменяемые ячейки наружу не выдаются. */
class FVM_GCValueBuffer
{
    fvm_detail::vector<FVM_Value> values_; /* Authoritative values, visible only to the owner. */
    FVM_GCReferencePages references_;     /* [GC:] Versions of the managed components. */
    unsigned long *losses_;               /* Owner-only debt; never touched by destruction. */
    FVM_Context *context_;                /* Borrowed owner for string ownership classification. */
    size_t object_slots_;                 /* Slots with non-null object or metadata. */
    size_t text_slots_;                   /* Owned text slots without an object/metatable edge. */


    /* [GC:] EN: Classify owned text without reading string bytes. Track even
     * during arena mode so switching to traced mode cannot miss old roots.
     * RU: Определить владение текстом без чтения байтов. Учитывать и в
     * режиме арены, чтобы после включения трассировки не потерять старые корни. */
    bool text_only(const FVM_Value &value) const
    {
        return value.type == FVM_VALUE_STRING && value.string && !value.metatable &&
            fvm_gc_owned_text(context_, value);
    }


    /* [GC:] EN: Add the tracked contents once, without traversing storage.
     * RU: Учесть содержимое один раз без обхода хранилища. */
    void record_all_losses()
    {
        if (losses_)
        {
            fvm_gc_add_loss(*losses_, object_slots_);
            if (fvm_gc_traces_text(context_))
            {
                fvm_gc_add_loss(*losses_, text_slots_);
            }
        }
    }


    /* [GC:] EN: Record removal of one existing cell, keeping both counts.
     * RU: Учесть снятие одной существующей ячейки, сохранив оба счётчика. */
    void remove_slot(const FVM_Value &value, const FVM_Value *next)
    {
        if (!losses_)
        {
            return;
        }
        if (fvm_gc_object_slot(value))
        {
            --object_slots_;
            fvm_gc_note_loss(*losses_, value, next, context_);
        }
        else if (text_only(value))
        {
            --text_slots_;
            fvm_gc_note_loss(*losses_, value, next, context_);
        }
    }


    /* [GC:] EN: Account for the new contents of a mutable cell.
     * RU: Учесть новое содержимое изменяемой ячейки. */
    void add_slot(const FVM_Value &value)
    {
        if (!losses_)
        {
            return;
        }
        if (fvm_gc_object_slot(value))
        {
            ++object_slots_;
        }
        else if (text_only(value))
        {
            ++text_slots_;
        }
    }

    FVM_GCValueBuffer(const FVM_GCValueBuffer &);            /* Keep one stable root scope per buffer. */
    FVM_GCValueBuffer &operator=(const FVM_GCValueBuffer &); /* Use resize and set for new contents. */

public:

    /* EN: Make an empty buffer. / RU: Создать пустое хранилище. */
    FVM_GCValueBuffer() : losses_(0), context_(0), object_slots_(0), text_slots_(0) {}


    /* [GC:] EN: Track mutations while the owner owns this buffer. Set before adding values.
     * RU: Учитывать изменения владельца; подключить до добавления значений. */
    void track_losses(unsigned long *counter, FVM_Context *context = 0)
    {
        losses_ = counter;
        context_ = context;
    }


    /* [GC:] EN: Record removal of all roots once, without traversing values or the heap.
     * Use only at actual root unlink, never from a background resource destructor.
     * RU: Учесть снятие всех корней без обхода значений или кучи, только при
     * отвязке активного корня; не из фонового деструктора ресурса. */
    void release_roots()
    {
        if (losses_)
        {
            record_all_losses();
            losses_ = 0;
            context_ = 0;
        }
    }


    /* EN: Borrow the owner-only values. / RU: Заимствовать значения владельца. */
    const fvm_detail::vector<FVM_Value> &values() const { return values_; }


    /* [GC:] EN: Borrow the tracing projection. / RU: Заимствовать отражение для обхода. */
    const FVM_GCReferencePages &references() const { return references_; }


    /* EN: Borrow value at index. / RU: Заимствовать значение с индексом index. */
    const FVM_Value &operator[](size_t index) const { return values_[index]; }


    /* EN: Borrow the last value. / RU: Заимствовать последнее значение. */
    const FVM_Value &back() const { return values_.back(); }


    /* EN: Report the number of used values. / RU: Вернуть число значений. */
    size_t size() const { return values_.size(); }


    /* EN: Report the allocated capacity. / RU: Вернуть выделенную ёмкость. */
    size_t capacity() const { return values_.capacity(); }


    /* EN: Check whether there are values. / RU: Проверить наличие значений. */
    bool empty() const { return values_.empty(); }


    /* EN: Borrow the owner-only start pointer. / RU: Заимствовать указатель на начало. */
    const FVM_Value *begin() const { return values_.begin(); }


    /* EN: Reserve space for count without changing values. / RU: Резервировать count ячеек. */
    void reserve(size_t count) { values_.reserve(count); }


    /* [GC:] EN: Write value to an existing index and publish its references.
     * RU: Записать value в существующий индекс и опубликовать ссылки. */
    void set(size_t index, const FVM_Value &value)
    {
        /* Equal managed references preserve both counters, even if a scalar
         * payload/length changes. / Равные ссылки сохраняют оба счётчика. */
        if (losses_ && (fvm_gc_has_reference(values_[index]) || fvm_gc_has_reference(value)) &&
            !(fvm_gc_references(values_[index]) == fvm_gc_references(value)))
        {
            remove_slot(values_[index], &value);
            add_slot(value);
        }
        fvm_gc_store_ref(references_, index, values_[index], value);
    }


    /* [GC:] EN: Write the last value. / RU: Записать последнее значение. */
    void set_back(const FVM_Value &value)
    {
        set(values_.size() - 1, value);
    }


    /* [GC:] EN: Store a plain Number at index. / RU: Записать простое число в index. */
    void set_number(size_t index, double number);


    /* [GC:] EN: Set the borrowed string text at index, preserving the old value on error.
     * RU: Записать заимствованную строку text в index либо сохранить прежнее значение при ошибке. */
    FVM_Result set_string(size_t index, const char *text);


    /* [GC:] EN: Append value and publish any references. / RU: Дописать value и опубликовать ссылки. */
    void push_back(const FVM_Value &value)
    {
        const size_t index = values_.size();
        values_.push_back(value);
        add_slot(values_[index]);
        if (fvm_gc_has_reference(values_[index]))
        {
            references_.store(index, fvm_gc_references(values_[index]));
        }
    }


    /* [GC:] EN: Remove the last value and its references. / RU: Удалить последнее значение и ссылки. */
    void pop_back()
    {
        if (!values_.empty())
        {
            remove_slot(values_.back(), 0);
        }
        if (!values_.empty() && fvm_gc_has_reference(values_.back()))
        {
            const FVM_GCReferences empty = {0, 0, 0};
            references_.store(values_.size() - 1, empty);
        }
        values_.pop_back();
    }


    /* [GC:] EN: Resize to count, clearing removed references, or leave unchanged on allocation failure.
     * RU: Изменить длину на count и убрать удалённые ссылки либо сохранить буфер при отказе выделения. */
    void resize(size_t count);


    /* [GC:] EN: Remove all values and their references. / RU: Удалить значения и их ссылки. */
    void clear()
    {
        if (losses_)
        {
            record_all_losses();
            object_slots_ = 0;
            text_slots_ = 0;
        }
        values_.clear();
        references_.clear();
    }


    /* [GC:] EN: Copy count existing elements to target from source with overlap allowed.
     * RU: Копировать count существующих элементов из source в target с допустимым перекрытием. */
    void move(size_t source, size_t count, size_t target);


    /* [GC:] EN: Reverse elements and their projected positions. / RU: Обратить порядок элементов и ссылок. */
    void reverse();


    /* [GC:] EN: Exchange storage with a vector of plain numeric values.
     * RU: Обменяться хранилищем с вектором простых числовых значений. */
    void replace_numbers(fvm_detail::vector<FVM_Value> &values);


    /* [GC:] EN: Borrow only the numeric payload of an unadorned Number at index.
     * RU: Заимствовать только число из простой ячейки Number с индексом index. */
    double *number_at(size_t index);
};
#endif
