/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bounded callback handles shared by FRE initialization, function
 * calls and finalization. Each scope owns its strings even after VM teardown.
 * RU: Ограниченные по памяти токены для создания контекста, вызова функций
 * и финализации FRE. Копии строк принадлежат кадру даже после удаления VM.
 */
#ifndef FVM_FRE_FRAME_HPP
#define FVM_FRE_FRAME_HPP /* Private scope / Внутренняя область. */
#include "fre_values_private.hpp"
#include "fre_geometry.hpp"
#include "flashvm/utf8.h"
#include "../details/hash_table.hpp"
#include "../gc/common/value_buffer.hpp"
#include <cstring>
#include <new>


namespace fvm_fre
{
typedef fvm_detail::map<uintptr_t, FVM_Value> Values; /* Per-call values / Значения вызова. */


/* EN: Return the payload budget of a live owner in bytes.
 * RU: Получить бюджет данных действующей VM owner в байтах. */
size_t budget_for(const FVM_Context *owner);


/* [GC:] EN: Recognize only ByteArray arguments from owner, without permanently
 * restricting their backing. Arguments remain rooted by the caller.
 * RU: Распознать только аргументы ByteArray владельца owner без постоянного
 * ограничения их памяти. Корни аргументов сохраняет вызывающий. */
bool byte_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Recognize a local BitmapData argument without retaining storage.
 * RU: Распознать локальный аргумент BitmapData без сохранения адреса памяти. */
bool bitmap_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Classify a supported owner-local resource, ARRAY or VECTOR.
 * Return FRE_TYPE_OBJECT for an unsupported object. No script dispatch.
 * RU: Определить локальный ресурс ARRAY или VECTOR. Для неподдерживаемого
 * объекта вернуть FRE_TYPE_OBJECT. Без скриптового вызова. */
FREObjectType collection_type(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Accept only a plain native timestamp in its live owner.
 * RU: Принимать только обычную нативную дату действующего владельца. */
bool date_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Accept only a local AVM2 Error with its internal class tag.
 * RU: Принимать только локальный Error AVM2 с внутренней меткой класса. */
bool error_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Recognize an ordinary owner-local Object data literal or instance
 * with the built-in Object prototype, no callable or opaque resource.
 * RU: Распознать обычный Object владельца с встроенным прототипом,
 * без вызываемого или непрозрачного ресурса. */
bool plain_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Accept a live ABC instance based on Object, held by its token.
 * RU: Допустить живой экземпляр ABC на базе Object, удерживаемый токеном. */
bool instance_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Use the validated receiver and name for a declared trait.
 * A non-null input selects assignment. RU: Обратиться по проверенному
 * имени к объявленному свойству получателя. Заданный input означает запись. */
FREResult guest_property(FREObject token, const char *name, FREObject *input, FREObject *out, FREObject *thrown);


/* [GC:] EN: Own independent primitive snapshots for one callback. The null
 * value has no token and can be returned directly by native code.
 * RU: Владеть независимыми снимками примитивов одного вызова. Для null
 * токен не нужен, нативный код может вернуть нулевой указатель. */
struct Frame
{
    Values values;        /* Primitive copies and borrowed resources / Копии примитивов и заимствованные ресурсы. */
    /* [GC:] EN: These identities are rooted by retained, only for this call.
     * RU: Идентификаторы удерживаются через retained только до возврата. */
    fvm_detail::map<uintptr_t, bool> fresh_objects;
    FVM_GCValueBuffer retained; /* Roots of extracted objects / Корни извлечённых объектов. */
    FVM_Context *owner;   /* NULL for lifecycle calls / NULL при создании и удалении. */
    FREObject acquired;   /* Sole live view token / Единственный токен захвата. */
    uint8_t *scratch;     /* Private writable copy / Изменяемая копия. */
    uint32_t *bitmap;    /* Straight ARGB32 copy / Копия ARGB32. */
    uint8_t *dirty;       /* One bit per pixel / Бит на пиксель. */
    uint32_t width;       /* Acquired dimensions / Размер захвата. */
    uint32_t height;      /* Acquired dimensions / Размер захвата. */
    bool alpha;           /* Acquired transparency / Прозрачность захвата. */
    bool marked;          /* At least one dirty pixel / Есть отмеченные пиксели. */
    size_t extent;        /* Copy size independent of caller / Размер независимо от вызывающего. */
    FVM_Value null_value; /* AS null / Значение null AS. */
    size_t available;     /* Remaining logical bytes / Остаток бюджета в байтах. */


    /* EN: Set the remaining budget and optional borrower context after argv charges.
     * RU: Установить остаток budget после учёта argv и необязательный context. */
    explicit Frame(size_t budget, FVM_Context *context = 0)
        : owner(context), acquired(0), scratch(0), bitmap(0), dirty(0), width(0), height(0),
          alpha(false), marked(false), extent(0), available(budget)
    {
        fvm_value_undefined(&null_value);
        null_value.type = FVM_VALUE_NULL;
    }


    /* EN: Drop uncommitted bytes and all string copies on both normal and exceptional exits.
     * RU: Освободить несохранённые байты и копии строк при обычном выходе и при исключении. */
    ~Frame()
    {
        delete[] scratch;
        delete[] bitmap;
        delete[] dirty;
        for (Values::iterator it = values.begin(); it != values.end(); ++it)
        {
            if (it->second.type == FVM_VALUE_STRING)
            {
                delete[] it->second.string;
            }
        }
    }


    /* EN: Resolve the object token by identity only. No caller-supplied
     * pointer is dereferenced. A missing entry indicates an invalid handle.
     * RU: Найти object только по номеру, не разыменовывая указатель извне.
     * Отсутствие записи означает недействительный дескриптор. */
    const FVM_Value *find(FREObject object) const
    {
        if (!object)
        {
            return &null_value;
        }
        Values::const_iterator it = values.find(reinterpret_cast<uintptr_t>(object));
        return it == values.end() ? 0 : &it->second;
    }


    /* [GC:] EN: Copy primitive input or borrow a supported local resource in a fresh
     * token out. If retain is true, add a separate GC root for object input.
     * Give strings a private NUL. Keep out unchanged on failure.
     * RU: Скопировать примитив input или заимствовать локальный ресурс
     * в токен out. При retain добавить корень объекта. Строки получают свой ноль.
     * При отказе out не меняется. */
    FREResult store(const FVM_Value &input, FREObject *out, bool retain = false)
    {
        if (!out)
        {
            return FRE_INVALID_ARGUMENT;
        }
        if (input.type == FVM_VALUE_NULL)
        {
            *out = 0;
            return FRE_OK;
        }
        const bool root = retain && input.type == FVM_VALUE_OBJECT;
        const size_t cost = sizeof(FVM_Value) * (root ? 2U : 1U);
        if (available < cost)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        FVM_Value value;
        size_t bytes = 0;
        if (input.type == FVM_VALUE_BOOLEAN)
        {
            fvm_value_boolean(&value, input.boolean != 0);
        }
        else if (input.type == FVM_VALUE_NUMBER)
        {
            fvm_value_number(&value, input.number);
        }
        else if (input.type == FVM_VALUE_OBJECT && owner && (byte_argument(owner, input) || bitmap_argument(owner, input) ||
            collection_type(owner, input) != FRE_TYPE_OBJECT || plain_argument(owner, input) || date_argument(owner, input) ||
            geometry_fields(owner, input) || color_argument(owner, input) || matrix_argument(owner, input) ||
            spatial_argument(owner, input) || error_argument(owner, input) || instance_argument(owner, input)))
        {
            value = input;
        }
        else if (input.type == FVM_VALUE_STRING)
        {
            const size_t size = fvm_value_string_size(&input);
            if (size >= available - sizeof(FVM_Value))
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            if (fvm_utf8_validate(input.string, size, 0) != FVM_UTF8_OK)
            {
                return FRE_INVALID_ARGUMENT;
            }
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_STRING;
            value.string_size = size;
            bytes = size + 1;
        }
        else
        {
            return FRE_TYPE_MISMATCH;
        }
        const uintptr_t token = fvm_fre_next_token();
        if (!token)
        {
            return FRE_ILLEGAL_STATE;
        }
        char *copy = 0;
        bool rooted = false;
        try
        {
            if (bytes)
            {
                copy = new char[bytes];
                std::memcpy(copy, input.string, bytes - 1);
                copy[bytes - 1] = 0;
                value.string = copy;
            }
            if (root)
            {
                retained.push_back(value);
                rooted = true;
            }
            values[token] = value;
        }
        catch (...)
        {
            if (rooted)
            {
                retained.pop_back();
            }
            delete[] copy;
            return FRE_INSUFFICIENT_MEMORY;
        }
        available -= cost + bytes;
        *out = reinterpret_cast<FREObject>(token);
        return FRE_OK;
    }

  private:

    /* EN: Disable copying owned string buffers. RU: Запретить копирование владельца строк. */
    Frame(const Frame &);


    /* EN: Disable assignment of the owning frame. RU: Запретить присваивание владельца строк. */
    Frame &operator=(const Frame &);
};

extern FVM_FRE_TLS Frame *current; /* Active callback on this thread / Текущий вызов потока. */


/* EN: While the current callback owns a view only its matching mark/release is legal.
 * RU: Пока обработчик владеет представлением, допустимы только его отметка и освобождение. */
inline bool holding_view()
{
    return current && current->acquired;
}


/* EN: Publish the frame to the callback thread only during native execution.
 * RU: Открыть кадр потоку вызова только на время выполнения нативного кода. */
struct Activation
{
    /* EN: Expose the borrowed frame after the reentry check.
     * RU: Установить заимствованный frame после проверки повторного входа. */
    explicit Activation(Frame &frame)
    {
        current = &frame;
    }


    /* EN: Clear the thread slot even on exceptions from the callback.
     * RU: Очистить слот потока и при исключениях обработчика. */
    ~Activation()
    {
        current = 0;
    }
};
}
#endif
