/* Copyright (c) 2026 bhgv
 * EN: Encode and bound the RTMP SharedObject application wire records.
 * RU: Кодировать и ограничивать сообщения SharedObject приложения RTMP.
 */
#ifndef FVM_REMOTE_SHARED_WIRE_HPP
#define FVM_REMOTE_SHARED_WIRE_HPP /* Internal SharedObject message codec. */
#include "sol.hpp"

namespace fvm_remote_shared
{


/* EN: Event codes within an RTMP SharedObject message.
 * RU: Коды событий внутри сообщения SharedObject RTMP. */
enum Event
{
    Use = 1,           /* Subscribe to the named object. */
    Release = 2,       /* End the subscription. */
    RequestChange = 3, /* Offer a named value. */
    Change = 4,        /* Server publishes one or more named values. */
    Success = 5,       /* Server acknowledges a named write. */
    Message = 6,       /* Broadcast a message with an AMF method and arguments. */
    Status = 7,        /* Server sends a code and level. */
    Clear = 8,         /* Empty the subscriber's data. */
    Remove = 9,        /* Server removes a named value. */
    RequestRemove = 10,/* Request deletion of a named value. */
    UseSuccess = 11    /* Server acknowledged the subscription. */
};


/* EN: Borrow counted bytes during an owner call.
 * RU: Заимствовать байты на время вызова у владельца. */
struct Input
{
    const unsigned char *data; /* Beginning of the unread wire segment. */
    size_t size;               /* Remaining bytes. */
};


/* EN: Read a network integer of width bytes, leaving input after that integer.
 * RU: Прочитать сетевое целое из width байтов и продвинуть input. */
bool integer(Input &input, unsigned int width, unsigned long &out);


/* EN: Read an untyped 16-bit-length UTF-8 name into out.
 * RU: Прочитать имя UTF-8 с двухбайтовой длиной. */
bool name(Input &input, fvm_detail::string &out);


/* EN: Copy the name, version and persistent flag into an empty message buffer.
 * RU: Записать имя, версию и флаг постоянства в пустой буфер сообщения. */
void header(fvm_sol::Bytes &out, const fvm_detail::string &name, unsigned long version, bool persistent);


/* EN: Append a bounded event with optional raw name and serialized value bytes.
 * RU: Добавить ограниченное событие с необязательным именем и байтами значений. */
FVM_Result append(fvm_sol::Bytes &out, Event kind, const fvm_detail::string *key, const fvm_sol::Bytes &values);


/* [GC:] EN: Encode borrowed AMF0 values or AVMPlus values within the RTMP message budget.
 * RU: Закодировать заимствованные значения AMF0 или AVMPlus в пределах бюджета сообщения RTMP. */
FVM_Result encode(FVM_Context *context, unsigned int encoding, size_t count, const FVM_Value *values,
                  fvm_sol::Bytes &out);


/* [GC:] EN: Decode the first value, advancing input only after complete decoding.
 * RU: Декодировать первое значение, продвинув input только при полном чтении. */
FVM_Result decode(FVM_Context *context, Input &input, FVM_Value &out);
}
#endif
