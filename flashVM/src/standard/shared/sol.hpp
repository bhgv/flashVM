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
    XML = 0x0f          /* Counted XML document text. */
};

typedef fvm_detail::vector<unsigned char> Bytes; /* Owned native buffer, independent of the managed heap. */
extern const unsigned char magic[10];            /* TCSO signature and fixed Flash local-file fields. */
const unsigned long signature = 0x00bfU;         /* Leading local-object file identifier. */
const unsigned long encoding = 0;                /* AMF0 local-object payload. */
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


/* [GC:] EN: Read a complete AMF0 local-object file into a fresh record. Factories are borrowed.
 * RU: Прочитать файл локального объекта AMF0 в новую запись. Фабрики заимствуются. */
FVM_Result read(FVM_Context *, FVM_Object *factories, const void *, size_t, FVM_Object **);


/* [GC:] EN: Write only enumerable user data. An empty record leaves output empty.
 * RU: Записать перечислимые пользовательские данные. Пустая запись даёт пустой результат. */
FVM_Result write(FVM_Context *, FVM_Object *data, const fvm_detail::string &name, Bytes &output);


/* [GC:] EN: Snapshot an argument list with a single AMF0 reference table and byte limit.
 * RU: Скопировать список аргументов с единой таблицей ссылок AMF0 и ограничением байтов. */
FVM_Result write_arguments(FVM_Context *, unsigned int, const FVM_Value *, size_t, Bytes &);


/* [GC:] EN: Decode the complete native argument buffer into values in the receiving context.
 * RU: Декодировать полный нативный буфер аргументов в значения принимающего контекста. */
FVM_Result read_arguments(FVM_Context *, FVM_Object *factories, const Bytes &, fvm_detail::vector<FVM_Value> &);
}
#endif
