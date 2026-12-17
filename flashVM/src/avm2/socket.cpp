/* Copyright (c) 2026 bhgv
 * [GC:] EN: Maintain independent Socket receive and flush buffers on the context owner.
 * RU: Хранить отдельные буферы чтения и отправки Socket в потоке-владельце.
 */
#include "socket.hpp"
#include "activation.hpp"
#include "amf3.hpp"
#include "amf_contracts.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/binary_socket.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
const size_t ReceiveLimit = 2UL * 1024UL * 1024UL; /* Bound data waiting for the guest to read it. */
const unsigned int SocketNotOpen = 2002; /* Player 9 Socket I/O requires an established connection. */

struct SocketBuffers
{
    ByteArray input;  /* Received bytes and the read cursor. */
    ByteArray output; /* Bytes staged by the guest until flush. */

    /* EN: Start a pair of empty big-endian buffers. / RU: Создать два пустых буфера в big-endian. */
    explicit SocketBuffers(unsigned int mode) : input(mode), output(mode) {}
};


/* EN: Destroy native buffers on the owner. / RU: Освободить нативные буферы во владельце. */
void release_socket(void *resource)
{
    delete static_cast<SocketBuffers *>(resource);
}


/* EN: Borrow initialized buffers of a checked Socket. / RU: Получить буферы проверенного Socket. */
SocketBuffers &buffers(FVM_Object &socket)
{
    return *static_cast<SocketBuffers *>(socket.resource);
}


/* [GC:] EN: Preserve unread data, append a counted packet and keep the cursor at the first unread byte.
 * RU: Сохранить непрочитанные данные, добавить пакет и установить курсор на первый непрочитанный байт. */
FVM_Result append_socket_input(ByteArray &input, const unsigned char *data, size_t count)
{
    const size_t remaining = input.available();
    if (count > ReceiveLimit - remaining)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (input.position)
    {
        if (remaining)
        {
            std::memmove(input.data.begin(), input.data.begin() + input.position, remaining);
        }
        input.data.resize(remaining);
        input.position = 0;
    }
    try
    {
        input.data.resize(remaining + count);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(input.data.begin() + remaining, data, count);
    return FVM_OK;
}
}


/* [GC:] EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
FVM_Result binary_socket_event(FVM_Object &socket, FVM_BinarySocketEvent event, const unsigned char *data, size_t size)
{
    FVM_ObjectRootScope root(socket.owner, &socket);
    FVM_ExecutionWorkScope work(socket.owner);
    LoaderEvent id = SocketClose;
    const char *text = 0;
    switch (event)
    {
    case FVM_BINARY_SOCKET_CONNECTED:
        id = SocketConnect;
        break;
    case FVM_BINARY_SOCKET_DATA:
        if (append_socket_input(buffers(socket).input, data, size) == FVM_OK)
        {
            id = SocketData;
            break;
        }
        fvm_connections::close_binary_socket(socket);
        text = "Socket receive buffer limit reached";
        id = LoadError;
        break;
    case FVM_BINARY_SOCKET_IO_ERROR:
        id = LoadError;
        text = "Socket connection failed";
        break;
    case FVM_BINARY_SOCKET_DENIED:
        id = SocketSecurityError;
        text = "Socket connection denied";
        break;
    case FVM_BINARY_SOCKET_CLOSED:
        break;
    }
    return loader_dispatch(&socket, id, size, text, work);
}


/* EN/RU: See socket.hpp. / См. socket.hpp. */
FVM_Result read_socket(FVM_Object &socket, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "connected"))
    {
        fvm_value_boolean(&out, fvm_connections::binary_socket_connected(socket));
        return FVM_OK;
    }
    if (core_name(name, "bytesAvailable") || core_name(name, "endian") || core_name(name, "objectEncoding"))
    {
        return read_byte_array(buffers(socket).input, name, out);
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See socket.hpp. / См. socket.hpp. */
FVM_Result write_socket(FVM_Object &socket, const FVM_Value &name, const FVM_Value &value)
{
    SocketBuffers &state = buffers(socket);
    if (core_name(name, "endian"))
    {
        FVM_Value order = value;
        const FVM_Result result = coerce(socket.owner, order, StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!core_name(order, "bigEndian") && !core_name(order, "littleEndian"))
        {
            return raise_error(socket.owner, NativeArgumentError, "Invalid Socket endian", FVM_AVM2_AMF_ENCODING_ERROR);
        }
        state.input.little = state.output.little = core_name(order, "littleEndian");
        return FVM_OK;
    }
    if (core_name(name, "objectEncoding"))
    {
        FVM_Value mode = value;
        const FVM_Result result = coerce(socket.owner, mode, UIntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (mode.number != FVM_AMF_ENCODING_3 && mode.number != FVM_AMF_ENCODING_0)
        {
            return raise_error(socket.owner, NativeArgumentError, "Invalid Socket objectEncoding", FVM_AVM2_AMF_ENCODING_ERROR);
        }
        state.input.encoding = state.output.encoding = static_cast<unsigned int>(mode.number);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See socket.hpp. / См. socket.hpp. */
size_t socket_arity(const FVM_Value &name)
{
    if (core_name(name, "connect"))
    {
        return 2;
    }
    if (core_name(name, "close") || core_name(name, "flush"))
    {
        return 0;
    }
    const size_t input = amf_stream_arity(NativeObjectInput, name);
    return input == FVM_AVM2_NO_METHOD ? amf_stream_arity(NativeObjectOutput, name) : input;
}


/* [GC:] EN/RU: See socket.hpp. / См. socket.hpp. */
FVM_Result SocketOperation::connect(FVM_Object &socket, const FVM_Value &host, const FVM_Value &port)
{
    FVM_Value hostname = host, number = port;
    FVM_Result status = frame_.coerce_operand(hostname, StringType, FVM_AVM2_NO_CLASS);
    fvm_detail::vector<FVM_Value> values(1);
    values[0] = hostname;
    FVM_ValueVectorRootScope roots(socket.owner, values);
    if (status == FVM_OK)
    {
        status = frame_.coerce_operand(number, IntType, FVM_AVM2_NO_CLASS);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_connections::connect_binary_socket(socket, values[0], static_cast<int>(number.number));
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(socket.owner, NativeIOError, "Invalid Socket address", 2004);
    }
    if (status == FVM_OK)
    {
        SocketBuffers &state = buffers(socket);
        state.input.data.clear();
        state.output.data.clear();
        state.input.position = 0;
        state.output.position = 0;
    }
    return status;
}


/* [GC:] EN/RU: See socket.hpp. / См. socket.hpp. */
FVM_Result SocketOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (count > 2)
    {
        return raise_error(script.context, NativeArgumentError, "Wrong Socket constructor arity",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Result result = new_library_value(script.context, NativeSocket, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object &socket = *out.object;
    SocketBuffers *state = new (std::nothrow) SocketBuffers(FVM_AMF_ENCODING_3);
    if (!state)
    {
        return FVM_OUT_OF_MEMORY;
    }
    socket.resource = state;
    socket.release_resource = release_socket;
    FVM_ObjectRootScope root(script.context, &socket);
    if (count && args[0].type != FVM_VALUE_NULL && args[0].type != FVM_VALUE_UNDEFINED)
    {
        result = connect(socket, args[0], count == 2 ? args[1] : fvm_movieclip_storage::number(0));
    }
    return result;
}


/* [GC:] EN/RU: See socket.hpp. / См. socket.hpp. */
FVM_Result SocketOperation::call(FVM_Object &socket, const FVM_Value &name,
                                 size_t count, const FVM_Value *args, FVM_Value &out)
{
    const bool output = amf_stream_arity(NativeObjectOutput, name) != FVM_AVM2_NO_METHOD;
    const size_t arity = socket_arity(name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (core_name(name, "connect"))
    {
        return count == 2 ? connect(socket, args[0], args[1]) :
            raise_error(socket.owner, NativeArgumentError, "Socket.connect takes two arguments",
                        FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool close = core_name(name, "close");
    const bool flush = core_name(name, "flush");
    if ((close || flush) && count)
    {
        return raise_error(socket.owner, NativeArgumentError, "Wrong Socket method arity",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!fvm_connections::binary_socket_connected(socket))
    {
        return raise_error(socket.owner, NativeIOError, "Socket is not connected", SocketNotOpen);
    }
    SocketBuffers &state = buffers(socket);
    if (close)
    {
        fvm_connections::close_binary_socket(socket);
        state.input.data.clear();
        state.output.data.clear();
        state.input.position = 0;
        state.output.position = 0;
        return FVM_OK;
    }
    if (flush)
    {
        const FVM_Result status = fvm_connections::send_binary_socket(socket, state.output.data.begin(), state.output.data.size());
        if (status != FVM_OK)
        {
            return raise_error(socket.owner, NativeIOError, "Socket write failed", 2031);
        }
        state.output.data.clear();
        state.output.position = 0;
        return FVM_OK;
    }
    return ByteArrayOperation(frame_).method(output ? state.output : state.input, name, count, args, out);
}
}
