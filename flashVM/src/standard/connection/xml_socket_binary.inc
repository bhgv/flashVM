/* Copyright (c) 2026 bhgv
 * EN: Owner-side binary Socket operations over the shared TCP attempt.
 * Included by xml_socket.cpp to keep its private attempt registry private.
 * RU: Операции Socket во владельце над общей попыткой TCP.
 * Включается в xml_socket.cpp для закрытого реестра попыток.
 */


/* EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
FVM_Result connect_binary_socket(FVM_Object &socket, const FVM_Value &value, int port)
{
#ifdef OS_PORTS
    const Origin source = origin(socket.owner);
    const fvm_detail::string host = value.type == FVM_VALUE_NULL ? source.domain :
        hostname(value.string, fvm_string_size(value));
    if (host.empty() || port < static_cast<int>(FVM_XML_SOCKET_FIRST_PORT) ||
        port > static_cast<int>(FVM_XML_SOCKET_LAST_PORT))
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


/* EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
size_t binary_socket_pending(FVM_Object &socket)
{
#ifdef OS_PORTS
    const FVM_XmlSocketConnection *entry = current(socket.owner, &socket);
    size_t pending = 0;
    double total = 0;
    if (entry && entry->connected)
    {
        fvm_xml_socket_job_progress(entry->job, false, pending, total);
    }
    return pending;
#else
    (void)socket;
    return 0;
#endif
}
