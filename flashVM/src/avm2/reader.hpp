/* Copyright (c) 2026 bhgv
 * EN: Read bounded ABC operands and records from borrowed bytes.
 * RU: Читать операнды и записи ABC в пределах заимствованного блока.
 */
#ifndef FVM_AVM2_READER_HPP
#define FVM_AVM2_READER_HPP
#include "abc_ids.h"
#include <cstddef>


/* EN: Borrow an immutable payload and advance only within its extent.
 * RU: Заимствовать неизменяемый блок и перемещаться только в его пределах. */
class FVM_ABCReader
{
    const unsigned char *data_; /* Borrowed ABC payload. */
    size_t size_;               /* Total payload bytes. */
    size_t cursor_;             /* Next unread byte. */

  public:

    /* EN: Read an ABC image from a checked offset.
     * RU: Читать образ ABC с проверенного смещения. */
    FVM_ABCReader(const unsigned char *data, size_t size, size_t offset = 4)
        : data_(data), size_(size), cursor_(offset)
    {
    }


    /* EN: Return the offset of the next unread byte.
     * RU: Вернуть смещение следующего непрочитанного байта. */
    size_t offset() const
    {
        return cursor_;
    }


    /* EN: Advance by bytes, returning false if the payload ends earlier.
     * RU: Перейти на bytes байтов, вернув false при выходе за границу. */
    bool skip(unsigned long bytes)
    {
        if (bytes > size_ - cursor_)
        {
            return false;
        }
        cursor_ += bytes;
        return true;
    }


    /* EN: Report the unread payload size. RU: Вернуть длину непрочитанной части. */
    size_t remaining() const
    {
        return size_ - cursor_;
    }


    /* EN: Read a signed little-endian 24-bit displacement.
     * RU: Прочитать знаковое 24-битное смещение от младшего байта. */
    bool signed24(long &delta)
    {
        unsigned int low, middle, high;
        if (!byte(low) || !byte(middle) || !byte(high))
        {
            return false;
        }
        const long raw = (long)low | ((long)middle << 8) | ((long)high << 16);
        delta = raw < 0x800000L ? raw : raw - 0x1000000L;
        return true;
    }


    /* EN: Consume one byte into value, returning false at the end.
     * RU: Прочитать байт в value, вернув false в конце блока. */
    bool byte(unsigned int &value)
    {
        if (cursor_ == size_)
        {
            return false;
        }
        value = data_[cursor_++];
        return true;
    }


    /* EN: Decode a variable-width integer with upper bits in the fifth byte
     * limited by mask. A missing terminator or high bits fail the read.
     * RU: Прочитать число переменной длины с маской mask пятого байта.
     * Незавершённое число или лишние старшие биты отклоняются. */
    bool number(unsigned long &value, unsigned int mask = 3)
    {
        value = 0;
        for (unsigned int shift = 0; shift <= 28; shift += 7)
        {
            unsigned int next;
            if (!byte(next) || (shift == 28 && (next & ~mask)))
            {
                return false;
            }
            value |= (unsigned long)(next & 0x7f) << shift;
            if (!(next & 0x80))
            {
                return true;
            }
        }
        return false;
    }


    /* EN: Consume count ordinary U30 operands without retaining their values.
     * RU: Прочитать count операндов U30 без сохранения значений. */
    bool numbers(unsigned long count)
    {
        unsigned long value;
        while (count != 0 && number(value))
        {
            --count;
        }
        return count == 0;
    }


    /* EN: Read a U30 length followed by that many U30 operands.
     * RU: Прочитать длину U30 и указанное число операндов U30. */
    bool list()
    {
        unsigned long count;
        return number(count) && numbers(count);
    }
};




/* EN: Static portions of a multiname, zero for omitted operands.
 * RU: Статические части имени. Необязательные операнды нулевые. */
struct FVM_ABCName
{
    unsigned int kind;    /* Encoded multiname kind. */
    unsigned long first;  /* First operand as encoded. */
    unsigned long second; /* Second operand as encoded. */
};


/* EN: Read a complete name record from reader into name; TypeName stores the
 * base and single argument (zero denotes *). Return false on malformed input.
 * RU: Прочитать полную запись имени из reader в name; TypeName сохраняет
 * базу и единственный аргумент (ноль означает *). Ошибочные данные отклоняются. */
inline bool fvm_abc_name(FVM_ABCReader &reader, FVM_ABCName &name)
{
    name.first = 0;
    name.second = 0;
    if (!reader.byte(name.kind))
    {
        return false;
    }
    switch (name.kind)
    {
    case FVM_ABC_QNAME:
    case FVM_ABC_QNAME_A:
    case FVM_ABC_MULTINAME:
    case FVM_ABC_MULTINAME_A:
        return reader.number(name.first) && reader.number(name.second);
    case FVM_ABC_RTQNAME:
    case FVM_ABC_RTQNAME_A:
    case FVM_ABC_MULTINAME_L:
    case FVM_ABC_MULTINAME_LA:
        return reader.number(name.first);
    case FVM_ABC_RTQNAME_L:
    case FVM_ABC_RTQNAME_LA:
        return true;
    case FVM_ABC_TYPE_NAME:
    {
        unsigned long arguments;
        return reader.number(name.first) && reader.number(arguments) &&
            arguments == FVM_ABC_TYPE_ARGUMENT_COUNT && reader.number(name.second);
    }
    default:
        return false;
    }
}

#endif
