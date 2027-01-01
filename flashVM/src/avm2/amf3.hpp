/* Copyright (c) 2026 bhgv
 * EN: Define the AMF3 data codec used by AVM2 ByteArray.
 * RU: Определить кодек данных AMF3 для ByteArray AVM2.
 */
#ifndef FVM_AVM2_AMF3_HPP
#define FVM_AVM2_AMF3_HPP
#include "amf3_ids.h"
#include "byte_array.hpp"

namespace fvm_avm2
{


enum Amf3Marker
{
    AmfUndefined = 0x00, /* Undefined primitive. */
    AmfNull = 0x01,      /* Null primitive. */
    AmfFalse = 0x02,     /* False primitive. */
    AmfTrue = 0x03,      /* True primitive. */
    AmfInteger = 0x04,   /* Signed U29. */
    AmfDouble = 0x05,    /* IEEE-754 network double. */
    AmfString = 0x06,    /* Referenced or inline UTF-8. */
    AmfDate = 0x08,      /* Referenced or inline UTC timestamp. */
    AmfArray = 0x09,     /* Referenced or inline dense/associative Array. */
    AmfObject = 0x0a,    /* Referenced or inline Object. */
    AmfByteArray = 0x0c  /* Referenced or inline ByteArray contents. */
};


/* EN: Read an ObjectEncoding constant or inspect a ByteArray class's default.
 * RU: Прочитать константу ObjectEncoding или значение по умолчанию класса ByteArray. */
FVM_Result amf_error(FVM_Context *, FVM_Result);
FVM_Result read_object_encoding_constant(const FVM_Value &key, FVM_Value &out);
unsigned int byte_array_default_encoding(const FVM_Object &klass);


/* [GC:] EN: Read one serialized object if input is null, otherwise write input.
 * Use the owner's execution/temporary memory budget; update the cursor only on success.
 * RU: При нулевом input прочитать одно значение, иначе записать input.
 * Учесть бюджет работы и памяти контекста и обновить курсор только при успехе. */
FVM_Result byte_array_object(Script &script, ByteArray &bytes, const FVM_Value *input, FVM_Value &out, size_t limit, unsigned int depth);


/* [GC:] EN: Decode a single AMF3 value from a borrowed range. Return used bytes on success.
 * RU: Декодировать одно значение AMF3 из переданного диапазона. При успехе вернуть длину записи. */
FVM_Result read_amf3(Script &script, const unsigned char *data, size_t size, unsigned int encoding,
                     size_t limit, unsigned int depth, FVM_Value &out, size_t &used);


/* EN: Encode one AMF3 value and publish its complete wire bytes on success.
 * RU: Закодировать одно значение AMF3 и вернуть полную запись при успехе. */
FVM_Result write_amf3(Script &script, const FVM_Value &value, size_t limit, size_t capacity, unsigned int depth, Bytes &out);


/* [GC:] EN: Encode a rooted data value without guest calls, using work,
 * a table budget and a wire capacity. Publish out only on success.
 * RU: Закодировать удерживаемые данные без гостевых вызовов с бюджетом
 * work, лимитом таблиц и длины записи. Выдать out при успехе. */
FVM_Result write_amf3_data(FVM_Context *context, FVM_ExecutionWorkScope &work, const FVM_Value &value,
    size_t limit, size_t capacity, Bytes &out);


/* [GC:] EN: Decode one record without guest calls. On success update the
 * remaining logical budget, used length and borrowed result together.
 * RU: Прочитать одну запись без вызова гостя. При успехе выдать остаток
 * бюджета, длину записи и заимствованный результат вместе. */
FVM_Result read_amf3_data(FVM_Context *context, FVM_ExecutionWorkScope &work,
    const unsigned char *data, size_t size, size_t &remaining, FVM_Value &out, size_t &used);


/* [GC:] EN: Encode one already rooted transport value without invoking guest callbacks.
 * RU: Закодировать удерживаемое значение транспорта без вызовов гостевого кода. */
FVM_Result write_amf3_transport(FVM_Context *context, const FVM_Value &value, size_t capacity, Bytes &out);


/* [GC:] EN: Decode one transport value and its consumed length without guest callbacks.
 * RU: Декодировать значение транспорта и его длину без вызовов гостевого кода. */
FVM_Result read_amf3_transport(FVM_Context *context, const unsigned char *data, size_t size,
                               FVM_Value &out, size_t &used);


/* [GC:] EN: Read a complete AMF3 SOL body into an owned Object, sharing references across fields.
 * RU: Прочитать тело SOL с AMF3 в объект владельца с общими ссылками между полями. */
FVM_Result read_amf3_sol_fields(FVM_Context *, const unsigned char *, size_t, FVM_Object **);


/* [GC:] EN: Append AMF3 SOL fields to the prepared header within the host storage limit.
 * No guest callbacks run, including during automatic writeback at teardown.
 * RU: Добавить поля SOL с AMF3 к готовому заголовку в пределах лимита хоста.
 * Код гостя не запускается, в том числе при автосохранении при завершении. */
FVM_Result write_amf3_sol_fields(FVM_Context *, FVM_Object &, Bytes &);
}
#endif
