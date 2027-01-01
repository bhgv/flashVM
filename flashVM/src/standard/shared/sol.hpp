/* Copyright (c) 2026 bhgv
 * EN: Shared AMF0 primitives for bounded Flash local object files.
 * RU: Общие примитивы AMF0 для ограниченных файлов локальных объектов Flash.
 */
#ifndef FVM_SHARED_SOL_HPP
#define FVM_SHARED_SOL_HPP /* Private local-object codec. */
#include "../../core/runtime.hpp"

#define FVM_SOL_MAX_BYTES FVM_AVM1_SHARED_MAX_BYTES /* Same bounded file size as the host contract. */
#define FVM_SOL_MAX_DEPTH 128U             /* Maximum nested AMF object depth. */
#define FVM_SOL_MAX_REFERENCES 65536UL     /* Number of addressable AMF0 complex objects. */
#define FVM_SOL_MAX_SHORT_STRING 65535U    /* Maximum UTF-8 bytes in a 16-bit string. */
#define FVM_SOL_ARRAY_MAX 0xffffffffUL     /* Maximum stored AVM1 Array length. */

class FVM_ExecutionWorkScope; /* Optional VM budget for a bare AS3 AMF0 value. */

namespace fvm_sol
{


/* EN: AMF0 wire markers read or written by the local-object codec.
 * RU: Коды AMF0, читаемые и записываемые кодеком локальных объектов. */
enum Marker
{
    NUMBER = 0x00,      /* Network-order IEEE double. */
    BOOLEAN = 0x01,     /* Single truth byte. */
    STRING = 0x02,      /* UTF-8 length with 16-bit prefix. */
    OBJECT = 0x03,      /* Named properties with an end marker. */
    NIL = 0x05,         /* Null. */
    UNDEFINED = 0x06,   /* Undefined. */
    REFERENCE = 0x07,   /* 16-bit reference to a preceding complex value. */
    ARRAY = 0x08,       /* Sparse or mixed Array with 32-bit length. */
    OBJECT_END = 0x09,  /* End of object or associative array properties. */
    STRICT_ARRAY = 0x0a, /* Dense Array with a value count. */
    DATE = 0x0b,        /* Milliseconds and legacy timezone. */
    LONG_STRING = 0x0c, /* UTF-8 length with 32-bit prefix. */
    UNSUPPORTED = 0x0d, /* AMF0 placeholder for an unsupported value. */
    XML = 0x0f,         /* Counted XML document text. */
    TYPED_OBJECT = 0x10, /* Registered class alias followed by named properties. */
    AVMPLUS = 0x11      /* One embedded AMF3 transport value. */
};

typedef fvm_detail::vector<unsigned char> Bytes; /* Owned native buffer, independent of the managed heap. */
extern const unsigned char magic[10];            /* TCSO signature and fixed Flash local-file fields. */
const unsigned long signature = 0x00bfU;         /* Leading local-object file identifier. */
const unsigned long encoding = 0;                /* AMF0 local-object payload. */
const unsigned long encoding_amf3 = 3;           /* AMF3 local-object payload. */
const size_t length_offset = 2;                   /* Payload length field follows the identifier. */
const size_t envelope_size = 6;                   /* Identifier and 32-bit payload length. */


/* EN: Propagate one bounded decoding or encoding failure to its API boundary.
 * RU: Передать ошибку ограниченного чтения или записи до границы API. */
struct Failure
{
    FVM_Result result; /* Exact result propagated at the owner boundary. */
};


/* EN: Stop processing with result when condition is false.
 * RU: Прервать обработку с result при ложном условии. */
void require(bool condition, FVM_Result result = FVM_INVALID_ARGUMENT);


/* EN: Require an IEEE byte layout and return true for little endian hosts.
 * RU: Проверить порядок байтов IEEE и вернуть true для little endian. */
bool little_double();


/* [GC:] EN: One local class to initialize after a complete decoded record is cached.
 * RU: Один локальный класс для инициализации после помещения целой записи в кэш. */
struct Initializer
{
    FVM_Object *instance;    /* Decoded member guarded by the caller's native barrier. */
    FVM_Object *constructor; /* Function resolved in the receiving movie. */
};

typedef fvm_detail::vector<Initializer> Initializers; /* Constructors queued in decode order. */


/* [GC:] EN: Read local data and prepare AMF0 class initializers. AS3 also accepts AMF3.
 * RU: Прочитать локальные данные и подготовить инициализацию классов AMF0. AS3 читает и AMF3. */
FVM_Result read(FVM_Context *, FVM_Object *factories, FVM_Object *registry,
                unsigned int version, const void *, size_t,
                FVM_Object **, Initializers &, bool accept_amf3 = false);


/* [GC:] EN: Write enumerable user data and registered aliases for the source movie version.
 * RU: Записать перечислимые данные и зарегистрированные имена версии исходного SWF. */
FVM_Result write(FVM_Context *, FVM_Object *data, FVM_Object *registry, const fvm_detail::string &name,
                 unsigned int version, Bytes &output, unsigned int mode = encoding);


typedef fvm_detail::map<unsigned long, fvm_detail::string> Aliases; /* Owned alias names by constructor slot. */


/* EN: Index registered constructor aliases for one getter-free write.
 * RU: Индексировать имена зарегистрированных конструкторов для одной записи без геттеров. */
void index_classes(FVM_Context *, FVM_Object *registry, unsigned int version, Aliases &);


/* EN: Borrow the alias of a stored constructor. / RU: Заимствовать имя сохранённого конструктора. */
const fvm_detail::string *class_alias(FVM_Object *object, const Aliases &, unsigned int version);


/* [GC:] EN: Attach a registered local prototype and return the constructor to run after decode.
 * RU: Установить зарегистрированный локальный прототип и вернуть конструктор для вызова после чтения. */
FVM_Object *attach_class(FVM_Context *, FVM_Object *instance, FVM_Object *registry, unsigned int version,
                         const fvm_detail::string &name);


/* [GC:] EN: Invoke the local constructors after caching the complete record.
 * RU: Вызвать локальные конструкторы после кэширования полной записи. */
FVM_Result initialize_classes(FVM_Context *, const Initializers &);


/* [GC:] EN: Snapshot an argument list with a single AMF0 reference table and byte limit.
 * RU: Скопировать список аргументов с единой таблицей ссылок AMF0 и ограничением байтов. */
FVM_Result write_arguments(FVM_Context *, unsigned int, const FVM_Value *, size_t, Bytes &);


/* [GC:] EN: Snapshot one AMF0 value or one strict array of count arguments
 * for HTTP remoting. Replace output only on success and honor the byte limit.
 * A work scope selects strict AS3 data encoding and charges value traversal.
 * RU: Скопировать значение AMF0 или строгий массив из count аргументов
 * для HTTP. Заменить выход только при успехе и соблюдать лимит байтов.
 * При work использовать строгий профиль данных AS3 и учитывать обход значений. */
FVM_Result write_remoting(FVM_Context *, unsigned int count, const FVM_Value *, size_t limit,
    bool arguments, Bytes &output, FVM_ExecutionWorkScope *work = 0);


/* [GC:] EN: Same record encoder, reporting space exhaustion separately for
 * a bounded host frame. The caller retains the input values and work scope.
 * RU: Тот же кодек с отдельным статусом исчерпания места в кадре хоста.
 * Входные значения и бюджет исполнения остаются у вызывающего. */
FVM_Result write_remoting(FVM_Context *, unsigned int count, const FVM_Value *, size_t limit,
    bool arguments, Bytes &output, FVM_ExecutionWorkScope *work, FVM_Result space_error);


/* [GC:] EN: Decode the complete native argument buffer into values in the receiving context.
 * RU: Декодировать полный нативный буфер аргументов в значения принимающего контекста. */
FVM_Result read_arguments(FVM_Context *, FVM_Object *factories, const Bytes &, fvm_detail::vector<FVM_Value> &);


/* [GC:] EN: Decode one bare AMF0 value on the context owner. If consumed is set,
 * allow following bytes and report the decoded length on success. factories
 * supplies known native Date/XML constructors when present. A work scope
 * selects AS3 read rules and distinguishes truncation as FVM_NOT_FOUND.
 * RU: Декодировать значение AMF0 в потоке-владельце. При ненулевом consumed
 * разрешить последующие байты и записать длину при успехе. factories может
 * предоставлять нативные конструкторы Date и XML. При work использовать
 * правила AS3 и возвращать FVM_NOT_FOUND при нехватке данных. */
FVM_Result read_value(FVM_Context *, FVM_Object *factories, const void *, size_t, FVM_Value *,
    size_t *consumed = 0, FVM_ExecutionWorkScope *work = 0);


/* [GC:] EN: As above. A non-null remaining selects callback-free native
 * data and charges decoded storage to this local copy of the host budget.
 * RU: Как выше. Ненулевой remaining выбирает данные без вызовов гостя.
 * Место под них вычитается из локальной копии бюджета хоста. */
FVM_Result read_value(FVM_Context *, FVM_Object *factories, const void *, size_t, FVM_Value *,
    size_t *consumed, FVM_ExecutionWorkScope *work, size_t *remaining);


/* [GC:] EN: Read uncounted transport arguments with one AMF0 identity table and bound count.
 * RU: Прочитать аргументы транспорта без счётчика с общей таблицей ссылок AMF0 и ограничением числа. */
FVM_Result read_sequence(FVM_Context *, const void *, size_t, size_t limit, fvm_detail::vector<FVM_Value> &);
}
#endif
