/* Copyright (c) 2026 bhgv
 * EN: Lower native buffered and rendezvous channels with typed frame storage.
 * RU: Трансляция буферизованных и синхронных каналов с типизированными слотами кадров. */
#include "internal.h"


/* EN: Select the native scalar mover, or a mapped mover for an aggregate.
 * RU: Выбрать нативное копирование скаляра либо копирование агрегата по карте. */
static int constructor(const Type *payload)
{
    switch (payload->kind)
    {
        case T_BYTE:
            return NEWCB;
        case T_INT:
            return NEWCW;
        case T_BIG:
            return NEWCL;
        case T_REAL:
            return NEWCF;
        default:
            return payload->pointer ? NEWCP : NEWCMP;
    }
}


/* EN: Allocate a channel from the declared payload type and optional int capacity.
 * RU: Создать канал по объявленному типу сообщения и необязательной ёмкости int. */
Value channel_create(Compiler *c, Site site)
{
    Site bound = find_child(site, "Expression");
    const Type *payload = read_type(c, c->implemented, find_child(site, "Type"));
    const Type *type = container_type(c, T_CHAN, payload, site);
    Value capacity = bound.node.kind ? expression(c, bound) : integer(c, site, 0);
    Value source = operand(ABSENT, 0);
    Value result;
    int op;
    if (!type || capacity.type != primitive(T_INT))
    {
        compiler_error(c, site, "channel capacity must be int");
        return (Value){0};
    }
    op = constructor(payload);
    if (op == NEWCMP)
    {
        Descriptor desc = {0};
        desc.size = payload->size;
        map_type(desc.roots, payload, 0);
        source = operand(IMMEDIATE, (int)add_descriptor(c, site, &desc));
    }
    result = temporary(c, type, site);
    emit(c, site, op, source, middle_value(c, site, capacity), result);
    return result;
}


/* EN: Receive the channel payload into a mapped frame slot and return that value.
 * RU: Принять сообщение в слот кадра с картой ссылок и вернуть значение. */
Value channel_recv(Compiler *c, Site site, Value channel)
{
    Value result;
    if (!channel.type || channel.type->kind != T_CHAN)
    {
        compiler_error(c, site, "receive requires a typed channel");
        return (Value){0};
    }
    result = temporary(c, channel.type->element, site);
    emit(c, site, RECV, channel, operand(ABSENT, 0), result);
    return result;
}


/* EN: Capture a stable payload before a potentially blocking send. Return the sent value.
 * RU: Сохранить сообщение в устойчивом слоте перед возможной блокировкой. Вернуть сообщение. */
Value channel_send(Compiler *c, Site site, Value channel, Value value)
{
    Value payload;
    if (!channel.type || channel.type->kind != T_CHAN)
    {
        compiler_error(c, site, "send requires a typed channel");
        return (Value){0};
    }
    payload = temporary(c, channel.type->element, site);
    move(c, site, value, payload);
    emit(c, site, SEND, payload, operand(ABSENT, 0), channel);
    return payload;
}
