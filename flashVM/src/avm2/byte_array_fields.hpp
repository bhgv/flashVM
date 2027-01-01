/* Copyright (c) 2027 bhgv
 * EN: Native ByteArray descriptors and codecs shared between AVM2 and FRE.
 * RU: Общие для AVM2 и FRE описания и кодеки встроенных методов ByteArray.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_FIELDS_HPP
#define FVM_AVM2_BYTE_ARRAY_FIELDS_HPP
#include "byte_array.hpp"

namespace fvm_avm2
{
namespace byte_fields
{


/* EN: Field encoding or higher-level ByteArray operation.
 * RU: Формат поля или высокоуровневая операция ByteArray. */
enum Codec
{
    Boolean,   /* Boolean byte / Логический байт. */
    Signed,    /* Signed integer / Знаковое целое. */
    Unsigned,  /* Unsigned integer / Беззнаковое целое. */
    Float,     /* Binary32 / Вещественное 32 бита. */
    Double,    /* Binary64 / Вещественное 64 бита. */
    UTF,       /* Length-prefixed UTF-8 / UTF-8 с длиной. */
    UTFBytes,  /* Raw UTF-8 / UTF-8 без длины. */
    MultiByte, /* Explicit charset / Явная кодировка. */
    Copy,      /* Transfer bytes / Перенос байтов. */
    Text,      /* Whole array / Весь массив. */
    AMF        /* Serialized object / Сериализованный объект. */
};


/* EN: One immutable descriptor. The caller never owns a table entry.
 * RU: Одно неизменяемое описание. Запись принадлежит таблице. */
struct Member
{
    const char *name;   /* Exact public method / Публичное имя. */
    Codec codec;        /* Encoding / Формат. */
    unsigned int arity; /* Declared arguments / Число аргументов. */
    unsigned int width; /* Fixed byte width or zero / Размер поля либо ноль. */
    bool input;         /* Read operation / Чтение. */
};


/* EN: Find a direct numeric, Boolean, text or copy method, else null.
 * RU: Найти прямой числовой, логический, копирующий или текстовый метод, иначе null. */
const Member *field(const FVM_Value &key);


/* EN: Convert checked field bits into out, without coercion.
 * RU: Преобразовать проверенные биты поля в out без приведения типов. */
void decode_number(const Member &member, uint64_t bits, FVM_Value &out);


/* EN: Encode a numeric value already converted to the required type.
 * RU: Закодировать уже приведённое к нужному типу число. */
uint64_t encode_number(Codec codec, double number);


/* EN: Select the readable UTF-8 prefix after a leading BOM and before
 * the first NUL. Adjust the borrowed span, never the number of bytes consumed.
 * RU: Выбрать часть UTF-8 после BOM до первого нуля. Изменить заимствованный
 * участок, сохраняя общее число потреблённых байтов отдельно. */
void utf8_span(const char *&data, size_t &size);


/* [GC:] EN: Decode the borrowed data span of size bytes on the context
 * owner. Charge work and return a VM string in out. Whole selects toString
 * BOM rules instead of the readUTF rules. The caller manages the cursor.
 * RU: Декодировать size байт data в потоке владельца context. Учесть work
 * и вернуть строку VM в out. whole выбирает правила BOM метода toString,
 * иначе правила readUTF. Курсором управляет вызывающий. */
FVM_Result decode_bytes(FVM_Context *context, FVM_ExecutionWorkScope &work,
    const char *data, size_t size, bool whole, FVM_Value &out);


/* [GC:] EN: Decode borrowed data of size bytes with the counted encoding
 * name into a VM string in out. Caller owns context and charges work.
 * RU: Декодировать size байт data по имени encoding в строку VM out.
 * Вызывающий владеет context и учитывает работу. */
FVM_Result decode_multibyte(FVM_Context *context, const FVM_Value &encoding,
    const unsigned char *data, size_t size, FVM_Value &out);


/* EN: Encode borrowed text for encoding within limit bytes into initially
 * empty encoded. Discard encoded on failure. No cursor change.
 * RU: Закодировать text по имени encoding в пределах limit байт в изначально
 * пустой encoded. При отказе отбросить encoded. Курсор не меняется. */
FVM_Result encode_multibyte(const FVM_Value &encoding, const FVM_Value &text,
    size_t limit, Bytes &encoded);
}
}
#endif
