/* Copyright (c) 2026 bhgv
 * EN: Encode RTMP commands and read only their bounded AMF0 response shape.
 * RU: Кодировать команды RTMP и читать ограниченные ответы AMF0.
 */
#include "rtmp_session_internal.h"
#include <string.h>

#define FVM_RTMP_AMF_SHORT_BYTES 2U   /* Length prefix of AMF0 string/key. */
#define FVM_RTMP_AMF_LONG_BYTES 4U    /* Length/count prefix of long strings and arrays. */
#define FVM_RTMP_AMF_NUMBER_BYTES 8U  /* IEEE double width in the AMF0 encoding. */
#define FVM_RTMP_AMF_DATE_BYTES 10U   /* Encoded time and reserved timezone bytes. */


/* EN: Compare a borrowed SDK string with a literal, using the counted size.
 * RU: Сравнить строку SDK с литералом по длине. */
int fvm_rtmp_value_is(const AVal *value, const char *literal)
{
    const size_t width = strlen(literal);
    return value->av_len >= 0 && (size_t)value->av_len == width && (!width || !memcmp(value->av_val, literal, width));
}


/* EN: Read a counted AMF0 short string without requiring a terminal NUL.
 * RU: Прочитать короткую строку AMF0 без требования завершающего нуля. */
static const char *read_short(const char *p, const char *end, AVal *value)
{
    unsigned int length;
    if ((size_t)(end - p) < FVM_RTMP_AMF_SHORT_BYTES)
    {
        return 0;
    }
    length = AMF_DecodeInt16(p);
    p += FVM_RTMP_AMF_SHORT_BYTES;
    if (length > (size_t)(end - p))
    {
        return 0;
    }
    value->av_val = (char *)p;
    value->av_len = (int)length;
    return p + length;
}


/* EN: Skip one AMF0 value while borrowing a top-level status code.
 * RU: Пропустить одно значение AMF0, заимствуя код статуса верхнего уровня. */
static const char *skip_amf(const char *p, const char *end, unsigned int depth, AVal *code);


/* EN: Skip named values through the object terminator, extracting its Boolean-independent code.
 * RU: Пропустить именованные значения до конца объекта и прочитать строку кода. */
static const char *skip_object(const char *p, const char *end, unsigned int depth, AVal *code)
{
    while (p && p < end)
    {
        AVal key;
        p = read_short(p, end, &key);
        if (!p || p == end)
        {
            return 0;
        }
        if (!key.av_len && *p == AMF_OBJECT_END)
        {
            return p + 1;
        }
        if (depth == 1U && *p == AMF_STRING && fvm_rtmp_value_is(&key, "code"))
        {
            p = read_short(p + 1, end, code);
        }
        else
        {
            p = skip_amf(p, end, depth, code);
        }
    }
    return 0;
}


/* EN: Skip one complete bounded value from p, returning null on malformed input.
 * RU: Пропустить одно ограниченное значение p, вернуть null при ошибке формата. */
static const char *skip_amf(const char *p, const char *end, unsigned int depth, AVal *code)
{
    unsigned int type;
    size_t size = 0, count;
    AVal string;
    if (p == end || depth >= FVM_RTMP_SESSION_AMF_DEPTH)
    {
        return 0;
    }
    type = (unsigned char)*p++;
    switch (type)
    {
    case AMF_NUMBER: size = FVM_RTMP_AMF_NUMBER_BYTES; break;
    case AMF_BOOLEAN: size = 1; break;
    case AMF_NULL:
    case AMF_UNDEFINED: break;
    case AMF_STRING: return read_short(p, end, &string);
    case AMF_DATE: size = FVM_RTMP_AMF_DATE_BYTES; break;
    case AMF_OBJECT: return skip_object(p, end, depth + 1U, code);
    case AMF_LONG_STRING:
    case AMF_ECMA_ARRAY:
    case AMF_STRICT_ARRAY:
        if ((size_t)(end - p) < FVM_RTMP_AMF_LONG_BYTES)
        {
            return 0;
        }
        size = AMF_DecodeInt32(p);
        p += FVM_RTMP_AMF_LONG_BYTES;
        if (type == AMF_ECMA_ARRAY)
        {
            return skip_object(p, end, depth + 1U, code);
        }
        if (type == AMF_STRICT_ARRAY)
        {
            for (count = 0; count < size && p; ++count)
            {
                p = skip_amf(p, end, depth + 1U, code);
            }
            return p;
        }
        break;
    default: return 0;
    }
    return size <= (size_t)(end - p) ? p + size : 0;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_decode_reply(const char *body, size_t size, FVM_RTMPReply *out)
{
    const char *p, *end = body + size;
    const char *object;
    memset(out, 0, sizeof(*out));
    if (!size || size > FVM_RTMP_SESSION_COMMAND_MAX || *body != AMF_STRING)
    {
        return 0;
    }
    p = read_short(body + 1, end, &out->method);
    if (!p || (size_t)(end - p) <= FVM_RTMP_AMF_NUMBER_BYTES || *p++ != AMF_NUMBER)
    {
        return 0;
    }
    out->transaction = AMF_DecodeNumber(p);
    p += FVM_RTMP_AMF_NUMBER_BYTES;
    object = p;
    if (p < end)
    {
        p = skip_amf(p, end, 0, &out->code);
    }
    if (p)
    {
        out->args = p;
        out->arg_size = (size_t)(end - p);
        if (out->transaction >= FVM_AVM1_RTMP_RPC_BASE)
        {
            return 1;
        }
        if (fvm_rtmp_value_is(&out->method, "onFCSubscribe") || fvm_rtmp_value_is(&out->method, "onFCUnsubscribe"))
        {
            if (p == end && object < end && (*object == AMF_OBJECT || *object == AMF_ECMA_ARRAY))
            {
                out->args = object;
                out->arg_size = (size_t)(end - object);
            }
            return 1;
        }
    }
    if (p && p < end && *p == AMF_NUMBER && (size_t)(end - p) > FVM_RTMP_AMF_NUMBER_BYTES)
    {
        out->stream = AMF_DecodeNumber(p + 1);
    }
    while (p && p < end)
    {
        p = skip_amf(p, end, 0, &out->code);
    }
    return p != 0;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_send_command(RTMP *link, const char *command, unsigned long transaction, int stream,
    const char *name, double argument)
{
    char buffer[RTMP_MAX_HEADER_SIZE + FVM_RTMP_SESSION_COMMAND_OUT];
    char *start = buffer + RTMP_MAX_HEADER_SIZE, *end = buffer + sizeof(buffer), *p;
    AVal method, stream_name;
    method.av_val = (char *)command;
    method.av_len = (int)strlen(command);
    p = AMF_EncodeString(start, end, &method);
    p = p ? AMF_EncodeNumber(p, end, (double)transaction) : 0;
    if (!p || p == end)
    {
        return 0;
    }
    *p++ = AMF_NULL;
    if (name)
    {
        stream_name.av_val = (char *)name;
        stream_name.av_len = (int)strlen(name);
        p = AMF_EncodeString(p, end, &stream_name);
    }
    if (p && (name || argument))
    {
        p = AMF_EncodeNumber(p, end, argument);
    }
    if (!p)
    {
        return 0;
    }
    return fvm_rtmp_send_packet(link, RTMP_PACKET_TYPE_INVOKE, stream, 0, start, (size_t)(p - start));
}
