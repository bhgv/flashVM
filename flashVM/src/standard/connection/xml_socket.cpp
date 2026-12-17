/* Copyright (c) 2026 bhgv
 * EN: Bind AVM1 XMLSocket methods and dispatch worker results on the context owner.
 * RU: Связать методы XMLSocket AVM1 и доставлять результаты в потоке-владельце.
 */
#include "connections.hpp"
#include "binary_socket.hpp"
#include "../../core/object_root_scope.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/optional_method.hpp"
#include "../xml/xml_internal.hpp"
#include "xml_socket_job.hpp"
#include "../../avm2/library_services.hpp"
#include <cstdlib>


/* [GC:] EN: One owner-local attempt. Only the native job reaches the worker.
 * RU: Одна попытка в потоке-владельце. Рабочий поток получает только нативную задачу. */
struct FVM_XmlSocketConnection
{
    FVM_XmlSocketConnection *next; /* Context list, including cancelled attempts awaiting reaping. */
    FVM_Object *object;            /* [GC:] Pinned until no callbacks can reach this attempt. */
    FVM_XmlSocketJob *job;         /* Owned worker; null for an asynchronous authorization failure. */
    bool binary;                   /* Deliver counted bytes and AVM2 events. */
    bool connected;                /* The owner accepted the connected event. */
    bool requires_policy;          /* The attempt had no direct permission. */
    bool active;                   /* Cancelled and terminal attempts never issue further callbacks. */
};

namespace fvm_connections
{
namespace
{
#ifdef OS_PORTS
const unsigned int max_jobs = 32;      /* Bound live and retired workers in one context. */
const unsigned int pump_events = 16;   /* Maximum deliveries per socket and host poll. */

/* EN: Release a dequeued native packet even if an event handler fails.
 * RU: Освободить извлечённый пакет даже при ошибке обработчика. */
class PacketScope
{
    FVM_XmlSocketPacket *packet_; /* Owned packet, or null for a control event. */
    PacketScope(const PacketScope &);
    PacketScope &operator=(const PacketScope &);

  public:
    /* EN: Adopt packet. / RU: Принять владение пакетом. */
    explicit PacketScope(FVM_XmlSocketPacket *packet) : packet_(packet) {}

    /* EN: Release the packet. / RU: Освободить пакет. */
    ~PacketScope() { std::free(packet_); }
};


/* EN: Find the current connection for object. / RU: Найти текущее соединение object. */
FVM_XmlSocketConnection *current(FVM_Context *context, FVM_Object *object)
{
    for (FVM_XmlSocketConnection *entry = context->xml_sockets; entry; entry = entry->next)
    {
        if (entry->active && entry->object == object)
        {
            return entry;
        }
    }
    return 0;
}


/* [GC:] EN: Cancel one attempt and release its instance pin on the owner, with no join.
 * RU: Отменить попытку и снять удержание экземпляра в потоке-владельце без ожидания. */
void retire(FVM_Context *context, FVM_XmlSocketConnection *entry)
{
    if (entry && entry->active)
    {
        entry->active = false;
        if (entry->job)
        {
            fvm_xml_socket_job_cancel(entry->job);
        }
        fvm_gc_unpin(context, entry->object);
        entry->object = 0;
    }
}


/* EN: Reap retired workers after their final publication, or join cancelled jobs on teardown.
 * RU: Освободить завершённые задачи, либо дождаться отменённых задач при удалении VM. */
void reap(FVM_Context *context, bool closing)
{
    FVM_XmlSocketConnection **link = &context->xml_sockets;
    while (*link)
    {
        FVM_XmlSocketConnection *entry = *link;
        if (closing)
        {
            retire(context, entry);
        }
        if (entry->active || (entry->job && !closing && !fvm_xml_socket_job_finished(entry->job)))
        {
            link = &entry->next;
            continue;
        }
        *link = entry->next;
        if (entry->job)
        {
            fvm_xml_socket_job_destroy(entry->job);
        }
        delete entry;
    }
}


/* [GC:] EN: Pin self and start a TCP attempt, or queue onConnect(false) when denied.
 * RU: Удержать self и начать TCP, либо поставить onConnect(false) при запрете. */
FVM_Result start(FVM_Context *context, FVM_Object *self, const Origin &source, const fvm_detail::string &host,
    unsigned int port, FVM_Value *out, bool binary = false)
{
    unsigned int count = 0;
    for (FVM_XmlSocketConnection *entry = context->xml_sockets; entry; entry = entry->next)
    {
        ++count;
    }
    if (count >= max_jobs)
    {
        return FVM_OK;
    }
    const bool allowed = context->xml_socket_policy
        ? context->xml_socket_policy(context->xml_socket_policy_data, source.source.c_str(), host.c_str(), port) != 0
        : !binary && source.remote && host == source.domain;
    FVM_XmlSocketPolicyProbe policy = {{0}, 0, {0}, false, 0};
    if (!allowed && !context->xml_socket_policy)
    {
        policy = xml_socket_policy_probes(context, source, host.c_str());
    }
    FVM_XmlSocketConnection *entry = new (std::nothrow) FVM_XmlSocketConnection;
    if (!entry)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_gc_pin(context, self);
    if (result != FVM_OK)
    {
        delete entry;
        return result;
    }
    entry->job = allowed || policy.master_port ? fvm_xml_socket_job_start(host.c_str(), port, policy, binary) : 0;
    retire(context, current(context, self));
    entry->object = self;
    entry->binary = binary;
    entry->connected = false;
    entry->requires_policy = !allowed;
    entry->active = true;
    entry->next = context->xml_sockets;
    context->xml_sockets = entry;
    fvm_value_boolean(out, 1);
    return FVM_OK;
}
#endif


/* [GC:] EN: Create an XMLSocket instance. / RU: Создать экземпляр XMLSocket. */
FVM_Result construct_socket(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *klass)
{
    return construct(context, self, argc, argv, out, klass);
}


/* [GC:] EN: Coerce host and port, then queue one connect attempt without doing DNS/TCP.
 * RU: Преобразовать узел и порт, затем поставить попытку в очередь без DNS/TCP. */
FVM_Result connect(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
#ifdef OS_PORTS
    if (!self || argc < 2)
    {
        return FVM_OK;
    }
    const Origin source = origin(context);
    fvm_detail::string host = source.domain;
    if (argv[0].type != FVM_VALUE_NULL && argv[0].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value converted;
        const FVM_Result result = fvm_exec_to_string(context, argv, &converted);
        if (result != FVM_OK)
        {
            return result;
        }
        host = hostname(converted.string, fvm_string_size(converted));
    }
    FVM_Value port;
    const FVM_Result result = fvm_exec_to_number(context, 0, argv + 1, &port);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!host.empty() && port.number >= FVM_XML_SOCKET_FIRST_PORT && port.number <= FVM_XML_SOCKET_LAST_PORT)
    {
        return start(context, self, source, host, static_cast<unsigned int>(port.number), out);
    }
#else
    (void)context;
    (void)self;
    (void)argc;
    (void)argv;
#endif
    return FVM_OK;
}


/* [GC:] EN: Copy an ActionScript string to the current attempt's outgoing packet queue.
 * RU: Скопировать строку ActionScript в очередь исходящих пакетов текущей попытки. */
FVM_Result send(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
#ifdef OS_PORTS
    if (argc && current(context, self))
    {
        FVM_Value text;
        const FVM_Result result = fvm_exec_to_string(context, argv, &text);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_XmlSocketConnection *entry = current(context, self);
        if (entry && entry->job)
        {
            fvm_xml_socket_job_send(entry->job, text.string, fvm_string_size(text));
        }
    }
#else
    (void)context;
    (void)self;
    (void)argc;
    (void)argv;
#endif
    return FVM_OK;
}


/* [GC:] EN: Cancel the current connection, including events queued before close.
 * RU: Отменить текущее соединение, включая уже поставленные в очередь события. */
FVM_Result close(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
#ifdef OS_PORTS
    retire(context, current(context, self));
#else
    (void)context;
    (void)self;
#endif
    return FVM_OK;
}


/* [GC:] EN: Default onData handler constructs an XML document and calls onXML.
 * RU: Стандартный onData создаёт документ XML и вызывает onXML. */
FVM_Result on_data(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *capture)
{
    if (!self || !argc)
    {
        return FVM_OK;
    }
    FVM_Object *xml = fvm_xml::edge(static_cast<FVM_Object *>(capture), "$socketXML");
    if (!xml)
    {
        return FVM_OK;
    }
    FVM_Object *document = 0;
    const FVM_Result result = fvm_function_construct(context, xml, 1, argv, &document);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Value value = fvm_xml::object(document);
    return fvm_object_call_optional_args(context, self, "onXML", 1, &value);
}


/* [GC:] EN: Default event is inert. / RU: Стандартное событие ничего не делает. */
FVM_Result noop(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return FVM_OK;
}

#ifdef OS_PORTS
/* [GC:] EN: Deliver up to one bounded batch, respecting close/reconnect from each callback.
 * RU: Доставить ограниченную порцию, учитывая close и повторное соединение из обработчика. */
FVM_Result dispatch(FVM_Context *context, FVM_XmlSocketConnection *entry)
{
    for (unsigned int i = 0; entry->active && i < pump_events; ++i)
    {
        FVM_XmlSocketPacket *packet = 0;
        const FVM_XmlSocketEvent event = entry->job
            ? fvm_xml_socket_job_next(entry->job, &packet) : FVM_XML_SOCKET_FAILED;
        if (event == FVM_XML_SOCKET_IDLE)
        {
            break;
        }
        PacketScope packet_owner(packet);
        FVM_Object *object = entry->object;
        FVM_ObjectRootScope root(context, object);
        FVM_Result result;
        FVM_Value value;
        if (entry->binary || fvm_avm2::service_value_id(context, object) == fvm_avm2::NativeXmlSocket)
        {
            const FVM_BinarySocketEvent id = event == FVM_XML_SOCKET_DATA ? FVM_BINARY_SOCKET_DATA :
                event == FVM_XML_SOCKET_CONNECTED ? FVM_BINARY_SOCKET_CONNECTED :
                event == FVM_XML_SOCKET_CLOSED ? FVM_BINARY_SOCKET_CLOSED :
                entry->requires_policy ? FVM_BINARY_SOCKET_DENIED : FVM_BINARY_SOCKET_IO_ERROR;
            if (event == FVM_XML_SOCKET_FAILED || event == FVM_XML_SOCKET_CLOSED)
            {
                retire(context, entry);
            }
            else if (event == FVM_XML_SOCKET_CONNECTED)
            {
                entry->connected = true;
            }
            result = (entry->binary ? fvm_avm2::binary_socket_event : fvm_avm2::xml_socket_event)(*object, id,
                packet ? reinterpret_cast<const unsigned char *>(packet + 1) : 0, packet ? packet->size : 0);
        }
        else if (event == FVM_XML_SOCKET_DATA)
        {
            const char *bytes = reinterpret_cast<const char *>(packet + 1);
            result = fvm_value_string_bytes(&value, bytes, packet->size);
            result = fvm_native_result(context, result, &value);
            if (result == FVM_OK)
            {
                result = fvm_object_call_optional_args(context, object, "onData", 1, &value);
            }
        }
        else if (event == FVM_XML_SOCKET_CLOSED)
        {
            retire(context, entry);
            result = fvm_object_call_optional(context, object, "onClose");
        }
        else
        {
            if (event == FVM_XML_SOCKET_FAILED)
            {
                retire(context, entry);
            }
            fvm_value_boolean(&value, event == FVM_XML_SOCKET_CONNECTED);
            result = fvm_object_call_optional_args(context, object, "onConnect", 1, &value);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
#endif
}

/* EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
FVM_Result connect_binary_socket(FVM_Object &socket, const FVM_Value &value, int port)
{
#ifdef OS_PORTS
    const Origin source = origin(socket.owner);
    const fvm_detail::string host = value.type == FVM_VALUE_NULL ? source.domain :
        hostname(value.string, fvm_string_size(value));
    if (host.empty() || port < FVM_XML_SOCKET_FIRST_PORT || port > FVM_XML_SOCKET_LAST_PORT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value accepted;
    fvm_value_boolean(&accepted, false);
    const FVM_Result result = start(socket.owner, &socket, source, host, static_cast<unsigned int>(port), &accepted, true);
    return result == FVM_OK && !accepted.boolean ? FVM_OUT_OF_MEMORY : result;
#else
    (void)socket;
    (void)value;
    (void)port;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
bool binary_socket_connected(FVM_Object &socket)
{
#ifdef OS_PORTS
    const FVM_XmlSocketConnection *entry = current(socket.owner, &socket);
    return entry && entry->connected;
#else
    (void)socket;
    return false;
#endif
}


/* EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
FVM_Result send_binary_socket(FVM_Object &socket, const unsigned char *data, size_t count)
{
#ifdef OS_PORTS
    FVM_XmlSocketConnection *entry = current(socket.owner, &socket);
    if (!entry || !entry->connected)
    {
        return FVM_NOT_FOUND;
    }
    return !count || fvm_xml_socket_job_send(entry->job, reinterpret_cast<const char *>(data), count) ? FVM_OK : FVM_ERROR;
#else
    (void)socket;
    (void)data;
    (void)count;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
void close_binary_socket(FVM_Object &socket)
{
    FVM_Value ignored;
    close(socket.owner, &socket, 0, 0, &ignored, 0);
}


const Binding xml_socket_bindings[] = { /* Append-only XMLSocket callback IDs. */
    {5020, 0, construct_socket},
    {5021, "connect", connect},
    {5022, "send", send},
    {5023, "close", close},
    {5024, "onData", on_data},
    {5025, "onConnect", noop},
    {5025, "onClose", noop},
    {5025, "onXML", noop},
    {0, 0, 0}};


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result stage_xml_socket(FVM_Context *context, Properties &globals)
{
    FVM_Object *klass = 0;
    const FVM_Result result = stage(context, globals, "XMLSocket", xml_socket_bindings,
        sizeof(xml_socket_bindings) / sizeof(xml_socket_bindings[0]) - 1, true, &klass);
    if (result == FVM_OK)
    {
        klass->properties["$socketXML"] = globals["XML"];
        klass->attributes["$socketXML"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        return stage_socket_security(context, globals);
    }
    return result;
}


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result poll_xml_socket(FVM_Context *context, int &pending)
{
#ifdef OS_PORTS
    FVM_Result result = FVM_OK;
    for (FVM_XmlSocketConnection *entry = context->xml_sockets; entry && result == FVM_OK; entry = entry->next)
    {
        result = dispatch(context, entry);
    }
    reap(context, false);
    if (context->xml_sockets)
    {
        pending = 1;
    }
    return result;
#else
    (void)context;
    (void)pending;
    return FVM_OK;
#endif
}


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
void close_xml_sockets(FVM_Context *context)
{
#ifdef OS_PORTS
    reap(context, true);
#endif
    close_xml_socket_policies(context);
}
}
