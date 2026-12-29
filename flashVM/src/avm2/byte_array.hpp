/* Copyright (c) 2026 bhgv
 * EN: Define the AVM2 ByteArray buffer and its native operations.
 * RU: Определить буфер AVM2 ByteArray и его нативные операции.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_HPP
#define FVM_AVM2_BYTE_ARRAY_HPP
#include "../details/vector.hpp"
#include "flashvm/value.h"
#include "flashvm/avm2_api_profile.h"
#include <stdint.h>

class FVM_WeakObjectRef;     /* Owner-thread weak subscription to a domain. */
class FVM_ExecutionWorkScope; /* Shared budget of a tick. */

namespace fvm_avm2
{
class Activation; /* Calling frame. */
class Script; /* Execution context and work scope. */
class SharedByteArena; /* Native-only group storage, independent of guest heaps. */
class ByteArrayReadAccess; /* Scoped native access. */
class ByteArrayWriteAccess; /* Scoped native mutation. */
typedef fvm_detail::vector<unsigned char> Bytes; /* Contiguous native byte storage. */

struct ByteArray
{
    Bytes data;          /* Owned bytes, including zero-filled gaps. */
    size_t read_end;     /* Visible prefix of the private URLStream buffer or SIZE_MAX. */
    size_t position;     /* Unsigned AS3 cursor, possibly beyond data. */
    bool little;        /* Selected order of multi-byte numbers. */
    unsigned int encoding; /* Object encoding independent of endian. */

  private:
    SharedByteArena *arena_; /* Retained group backing or null / Удерживаемая память группы либо null. */
    size_t shared_id_; /* Stable slot when attached / Стабильный слот при привязке. */
    bool local_only_; /* Legacy raw consumer claimed buffer / Буфер закреплён за локальным потребителем. */
    size_t backing_borrows_; /* Active backing borrows / Активные заимствования памяти. */
    fvm_detail::vector<FVM_WeakObjectRef *> domains_; /* Owned weak subscription edges. */
    friend class ByteArrayReadAccess;
    friend class ByteArrayWriteAccess;
    friend class ByteArrayBackingScope;
    ByteArray(const ByteArray &);
    ByteArray &operator=(const ByteArray &);

  public:

    /* EN: Start an empty big-endian buffer with enc as its object encoding.
     * RU: Создать пустой буфер big-endian с кодировкой объектов enc. */
    explicit ByteArray(unsigned int enc) : read_end(static_cast<size_t>(-1)), position(0), little(false), encoding(enc),
        arena_(0), shared_id_(0), local_only_(false), backing_borrows_(0)
    {
    }

    /* [GC:] EN: Unlink weak subscriptions when this buffer is released.
     * RU: Удалить слабые подписки при освобождении буфера. */
    ~ByteArray();

    /* [GC:] EN: Add/remove a weak subscriber; prune dead domains during checks.
     * RU: Добавить/удалить слабую подписку; удалять мёртвые домены при проверке. */
    FVM_Result subscribe(FVM_Object &domain);
    void unsubscribe(const FVM_Object &domain);
    bool domain_subscribed();

    /* EN: Return current available byte count, under shared guard when attached.
     * RU: Вернуть доступное число байт под lock общего буфера при привязке. */
    size_t available() const;

    /* EN: Report local attachment state; only owner modifies it.
     * RU: Проверить состояние привязки; меняет только владелец. */
    bool shared() const { return arena_ != 0; }

    /* EN: Permanently restrict an unshared buffer for legacy raw native consumers.
     * RU: Закрепить локальный буфер за прежними нативными потребителями. */
    bool restrict_to_local();

    /* EN: Publish or detach storage in the current group, transactionally.
     * RU: Транзакционно опубликовать либо отделить хранилище текущей группы. */
    FVM_Result set_shareable(Script &script, bool enabled);

    /* EN: Import stable native slot from a live group, no guest heap pointers.
     * RU: Импортировать стабильный слот живой группы без указателей на кучу. */
    FVM_Result attach_shared(SharedByteArena &arena, size_t id);

    /* EN: Borrow identity while this facade is alive; null for local buffers.
     * RU: Заимствовать ID на время жизни объекта; null для локальных буферов. */
    SharedByteArena *shared_arena() const { return arena_; }
    size_t shared_id() const { return shared_id_; }

    /* EN: Drop native reference when destroying the facade.
     * RU: Освободить нативную ссылку при удалении объекта. */
    void release_shared();
};


/* EN: Get the local buffer of value. / RU: Получить локальный буфер value. */
ByteArray *byte_array(FVM_Context *context, const FVM_Value &value);


/* EN: Refuse shared buffers; claim local storage for an unaudited raw consumer.
 * RU: Отклонить общий буфер; закрепить локальное хранилище за прежним потребителем. */
ByteArray *local_byte_array(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Make an empty local ByteArray with the selected encoding.
 * RU: Создать пустой локальный ByteArray с указанной кодировкой объектов. */
FVM_Result new_byte_array(FVM_Context *context, unsigned int encoding, FVM_Value &out);


/* [GC:] EN: Make an empty buffer in script using ByteArray.defaultObjectEncoding.
 * RU: Создать пустой буфер в script с текущим ByteArray.defaultObjectEncoding. */
FVM_Result new_byte_array(Script &script, FVM_Value &out);


/* EN: Return the named Endian constant. / RU: Вернуть именованную константу Endian. */
FVM_Result read_endian(const FVM_Value &key, FVM_Value &out);


/* EN: Read a ByteArray property or byte index. / RU: Прочитать свойство или индекс ByteArray. */
FVM_Result read_byte_array(const ByteArray &bytes, const FVM_Value &key, FVM_Value &out, FVM_Context *context = 0);

/* EN: Exact shareable property available only at FP11.5.
 * RU: Точное свойство shareable доступно только с FP11.5. */
bool byte_array_shareable_member(const FVM_Value &key);
bool byte_array_shareable_admitted(FVM_Context *context);


/* EN: Test whether a property or index exists. / RU: Проверить наличие свойства или индекса. */
bool has_byte_array_member(const ByteArray &bytes, const FVM_Value &key, FVM_Context *context = 0);


/* EN: Find a ByteArray method's declared arity. / RU: Найти объявленное число параметров метода. */
size_t byte_array_arity(const FVM_Value &key, FVM_Context *context = 0);


/* EN: Identify AIR51 Base64 and hex traits, and gate on the calling domain.
 * RU: Определить трейты Base64 и hex AIR51 и проверить вызывающий домен. */
bool binary_text_member(const FVM_Value &key, bool factory);
size_t binary_text_arity(FVM_Context *context, const FVM_Value &key, bool factory);


/* EN: Identify compression names and caller-visible arity.
 * RU: Распознать имена сжатия и число аргументов для профиля вызывающего. */
bool byte_array_compression_member(const FVM_Value &key);
size_t byte_array_compression_arity(FVM_Context *context, const FVM_Value &key);


/* EN: Recognize FP11.5 CAS names and active caller arity.
 * RU: Распознать имена CAS FP11.5 и арность в профиле вызывающего. */
bool byte_array_atomic_member(const FVM_Value &key);
size_t byte_array_atomic_arity(FVM_Context *context, const FVM_Value &key);

/* EN: Resolve the versioned constants without allocating a class instance.
 * RU: Разрешить версионные константы без создания экземпляра класса. */
FVM_Result read_compression_constant(const FVM_Value &key, FVM_Value &out, FVM_AVM2ApiProfile level);


/* EN: Share the cursor-independent endian codec. / RU: Переиспользовать кодек порядка байтов. */
uint64_t read_byte_word(const unsigned char *data, size_t width, bool little);
void write_byte_word(unsigned char *data, size_t width, bool little, uint64_t bits);


/* EN: Bound native allocation and charge work in chunks.
 * RU: Ограничить нативные выделения и учитывать работу блоками. */
size_t byte_array_limit(FVM_Context *context); /* EN/RU: Owner memory bound / Граница памяти владельца. */
size_t byte_array_limit(Script &script);
FVM_Result charge_byte_array(FVM_ExecutionWorkScope &work, size_t size);
FVM_Result charge_byte_array(Script &script, size_t size);
FVM_Result resize_byte_array(Script &script, Bytes &data, size_t size);


/* EN: Resize a managed ByteArray without violating a live domain subscription.
 * RU: Изменить ByteArray, сохранив минимальный размер для живой подписки домена. */
FVM_Result resize_byte_array(Script &script, ByteArray &bytes, size_t size);


/* EN: Resize detached bytes under the caller's limit and shared work budget.
 * RU: Изменить размер отдельных байтов с лимитом и бюджетом работы вызывающего. */
FVM_Result resize_amf_bytes(FVM_ExecutionWorkScope &work, Bytes &data, size_t size, size_t limit);


class ByteArrayOperation
{
    Activation &frame_; /* Rooted operands and coercion in the active AVM2 call. */

    /* EN: Convert one operand with the calling frame's AS3 rules.
     * RU: Преобразовать операнд по правилам AS3 в текущем кадре. */
    FVM_Result argument_number(const FVM_Value &value, bool integer, double &out);
    FVM_Result argument_text(const FVM_Value &value, FVM_Value &out);

    /* EN: Coerce and validate an objectEncoding property value.
     * RU: Преобразовать и проверить значение свойства objectEncoding. */
    FVM_Result object_encoding(const FVM_Value &value, unsigned int &encoding);

    /* EN: Copy ranges, or read/write encoded text at the cursor.
     * RU: Копировать диапазоны или читать/писать кодированный текст начиная с курсора. */
    FVM_Result copy(ByteArray &bytes, bool read, size_t count, const FVM_Value *args);
    FVM_Result shared_copy(ByteArray &bytes, ByteArray &other, bool read, size_t offset, size_t amount);
    FVM_Result read_text(ByteArray &bytes, bool whole, bool prefixed, const FVM_Value *count, FVM_Value &out);
    FVM_Result write_text(ByteArray &bytes, bool prefixed, const FVM_Value &value);


    /* [GC:] EN: Convert the counted text/length and charset in args, then commit bytes or the read cursor.
     * RU: Преобразовать строку или длину и кодировку из args, затем сохранить байты или позицию. */
    FVM_Result multibyte(ByteArray &bytes, bool read, const FVM_Value *args, FVM_Value &out);

    /* EN: Compare and swap a local aligned signed word or length after coercion.
     * RU: Сравнить и заменить выровненное локальное слово int либо длину после приведения. */
    FVM_Result atomic(ByteArray &bytes, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Dispatch compression after profile and argument validation.
     * RU: Выполнить сжатие после проверки профиля и аргументов. */
    FVM_Result compression(ByteArray &bytes, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);

  public:

    /* EN: Borrow frame for one native call. / RU: Заимствовать кадр для одного нативного вызова. */
    explicit ByteArrayOperation(Activation &frame) : frame_(frame) {}

    /* EN: Construct a buffer or perform the explicit AS3 cast.
     * RU: Создать буфер или выполнить явное приведение AS3. */
    FVM_Result construct(bool cast, size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Assign a ByteArray property or byte. / RU: Записать свойство или байт ByteArray. */
    FVM_Result write(ByteArray &bytes, const FVM_Value &key, const FVM_Value &value);

    /* EN: Assign ByteArray.defaultObjectEncoding on its class token.
     * RU: Записать ByteArray.defaultObjectEncoding в объект класса. */
    FVM_Result write_default_encoding(FVM_Object &klass, const FVM_Value &value);

    /* [GC:] EN: Convert whole buffers or decode into the cursor. Null bytes selects a factory.
     * RU: Преобразовать весь буфер или записать по курсору. Нулевой bytes означает фабрику. */
    FVM_Result binary_text(ByteArray *bytes, const FVM_Value &key, size_t count,
        const FVM_Value *args, FVM_Value &out);


    /* EN: Dispatch a method with checked arity. / RU: Вызвать метод с проверкой числа параметров. */
    FVM_Result method(ByteArray &bytes, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);
};


/* EN: Copy counted VM text to UTF-8 output, replacing lone surrogates.
 * RU: Скопировать строку VM с известной длиной, заменяя одиночные суррогаты. */
void store_byte_utf8(unsigned char *output, const char *input, size_t size);


/* EN: Run a zlib transform and publish the buffer only on success.
 * RU: Преобразовать буфер через zlib и заменить его только при успехе. */
FVM_Result byte_array_zlib(Script &script, ByteArray &bytes, bool decompress, bool raw = false);

/* EN: Transform LZMA-alone bytes with a known size and bounded scratch.
 * RU: Преобразовать LZMA-alone с известным размером и ограниченной рабочей памятью. */
FVM_Result byte_array_lzma(Script &script, ByteArray &bytes, bool decompress);
}
#endif
