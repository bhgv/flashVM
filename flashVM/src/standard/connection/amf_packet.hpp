/* Copyright (c) 2026 bhgv
 * EN: Wire records for the bounded AMF0 HTTP remoting envelope.
 * RU: Записи двоичного конверта AMF0 для вызовов по HTTP.
 */
#ifndef FVM_NET_AMF_PACKET_HPP
#define FVM_NET_AMF_PACKET_HPP /* Private packet codec. */
#include "../shared/sol.hpp"

#define FVM_AMF_PACKET_MAX_BYTES (1024UL * 1024UL) /* Maximum accepted or emitted HTTP packet. */
#define FVM_AMF_PACKET_MAX_HEADERS 32U              /* Maximum headers in an envelope. */
#define FVM_AMF_PACKET_MAX_CALLS 64U                /* Maximum calls or responses in one envelope. */
#define FVM_AMF_PACKET_MAX_NAME 4096U               /* Maximum counted command or header name. */

namespace fvm_amf
{


/* EN: Own one serialized header or command body with its wire name.
 * RU: Владеть сериализованным заголовком или телом вызова и его именем. */
struct Record
{
    fvm_detail::string name; /* Header name or target command. */
    fvm_sol::Bytes body;     /* AMF0 payload with an independent reference table. */
    bool required;          /* Header must-understand flag, ignored for commands. */
};

typedef fvm_detail::vector<Record> Records; /* Copyable request records in wire order. */


/* [GC:] EN: Stage a decoded result and responder index under the owner native barrier.
 * RU: Подготовить результат и индекс получателя под барьером владельца. */
struct Reply
{
    FVM_Value value;      /* [GC:] Decoded value held through owner dispatch. */
    unsigned int call;    /* One-based position in this request, or zero to ignore. */
    bool error;           /* Deliver to onStatus instead of onResult. */
};

typedef fvm_detail::vector<Reply> Replies; /* Staged decoded replies in server order. */


/* [GC:] EN: Encode count rooted arguments as one transport value with the selected
 * encoding. A call wraps them in an Array, while a header carries one value.
 * RU: Закодировать count удерживаемых аргументов в выбранном формате.
 * Вызов оборачивает их в Array, заголовок несёт одно значение. */
FVM_Result encode_arguments(FVM_Context *context, unsigned int encoding, size_t count,
                            const FVM_Value *args, size_t limit, bool array, fvm_sol::Bytes &out);


/* EN: Encode records into a fresh bounded HTTP envelope. Output only on success.
 * RU: Записать записи в ограниченный HTTP-конверт. Выход только при успехе. */
FVM_Result encode(const Records &headers, const Records &calls, fvm_sol::Bytes &out,
                  unsigned int encoding = FVM_AMF_ENCODING_0);


/* [GC:] EN: Parse a complete bounded packet in context. Borrow factories for native Date/XML.
 * RU: Разобрать полный пакет в context. Заимствовать фабрики для Date/XML. */
FVM_Result decode(FVM_Context *context, FVM_Object *factories, const void *input, size_t count, Replies &out);
}
#endif
