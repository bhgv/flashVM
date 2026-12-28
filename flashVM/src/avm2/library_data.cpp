/* Copyright (c) 2026 bhgv
 * [GC:] EN: Load resource bytes through VFS and dispatch typed callbacks in the owner context.
 * RU: Загружать ресурсы через VFS и доставлять типизированные вызовы в контексте владельца.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "../standard/external_interface_policy.hpp"
#include "library_mixer.hpp"
#include "library_scene_values.hpp"
#include "library_dictionary.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "url_request.hpp"
#include "loader_job.hpp"
#include "library_data_job.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "socket.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/stop_all_sounds.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Dispatch a supported AMF result or status to the owner's action function.
 * RU: Доставить результат или состояние AMF функции владельца. */
template <unsigned long slot>
FVM_Result responder_callback(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
                               FVM_Value *out, void *)
{
    FVM_Object *callback = load_object(self, slot);
    if (!callback)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    FVM_ExecutionWorkScope work(context);
    return deliver_function(callback, count, args, work);
}


/* EN: Select IDataInput byte reads and keep ByteArray write-only operations private.
 * RU: Выбирать методы чтения IDataInput, оставляя методы записи ByteArray закрытыми. */
bool stream_read(const FVM_Value &name)
{
    size_t size = fvm_value_string_size(&name);
    return size > 4 && !std::memcmp(name.string, "read", 4) && byte_array_arity(name) != FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Borrow the stream's managed backing buffer.
 * RU: Заимствовать управляемый буфер потока. */
ByteArray *stream_bytes(FVM_Context *context, FVM_Object &stream)
{
    return local_byte_array(context, load_slot(&stream, DataValue));
}


}


/* [GC:] EN: Cancel the current request and stop exposing buffered bytes.
 * Only the active job may discard a buffer still borrowed by its provider.
 * RU: Отменить запрос и закрыть доступ к байтам. Буфер, заимствованный
 * поставщиком, освобождает только активный запрос. */
static void close_data(FVM_Object &receiver, GlobalNative id)
{
    FVM_Object *job = load_object(&receiver, DataOperation);
    if (id == NativeURLStream)
    {
        ByteArray &buffer = *stream_bytes(receiver.owner, receiver);
        buffer.read_end = 0;
        buffer.position = 0;
        if (!job)
        {
            Bytes empty;
            buffer.data.swap(empty);
        }
    }
    if (job)
    {
        release_load_job(job);
    }
}


/* [GC:] EN: Read basic service values or delegate to the CSS implementation.
 * RU: Прочитать поля служб либо передать запрос реализации CSS. */
FVM_Result read_service_data(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                             const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeDictionary)
    {
        bool present = false;
        return dictionary_read(*receiver.object, name, out, present);
    }
    if (id == NativeURLLoader)
    {
        if (core_name(name, "data") || core_name(name, "dataFormat"))
        {
            out = load_slot(receiver.object, core_name(name, "data") ? DataValue : DataFormat);
            return FVM_OK;
        }
        if (core_name(name, "bytesLoaded") || core_name(name, "bytesTotal"))
        {
            out = load_slot(receiver.object, core_name(name, "bytesLoaded") ? DataCount : DataTotal);
            return FVM_OK;
        }
    }
    if (id == NativeURLStream)
    {
        if (core_name(name, "connected"))
        {
            out = load_slot(receiver.object, DataConnected);
            return FVM_OK;
        }
        if (core_name(name, "endian") || core_name(name, "objectEncoding") || core_name(name, "bytesAvailable"))
        {
            return read_byte_array(*stream_bytes(context, *receiver.object), name, out);
        }
    }
    if ((id == NativeSoundMixer || id == NativeMicrophone) && core_name(name, "soundTransform"))
    {
        return read_sound_transform(*context, id == NativeMicrophone ? receiver.object : 0, out);
    }
    if (id == NativeSoundMixer && core_name(name, "bufferTime"))
    {
        out = number(static_cast<double>(context->avm1_sound_buffer_seconds));
        return FVM_OK;
    }
    if (id == NativeStyleSheet)
    {
        return read_styles(context, *receiver.object, name, out);
    }
    if (id == NativeSound || id == NativeSoundChannel)
    {
        return read_sound_service(context, receiver, id, name, out);
    }
    if (id == NativeExternalInterface)
    {
        if (core_name(name, "objectID"))
        {
            out = object(0);
            return FVM_OK;
        }
        if (core_name(name, "marshallExceptions"))
        {
            fvm_value_boolean(&out, fvm_external_marshall_exceptions(context));
            return FVM_OK;
        }
    }
    return read_diagnostic(context, receiver, id, name, out);
}


/* [GC:] EN: Update the writable URL loader and byte-stream configuration.
 * RU: Изменить записываемые поля загрузчика и потока. */
FVM_Result write_service_data(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                              const FVM_Value &name, const FVM_Value &value)
{
    if (id == NativeExternalInterface && core_name(name, "marshallExceptions"))
    {
        FVM_Value flag = value;
        const FVM_Result result = coerce(context, flag, BooleanType);
        if (result == FVM_OK)
        {
            context->global->properties[FVM_EXTERNAL_MARSHALL_KEY] = flag;
        }
        return result;
    }
    if (id == NativeDictionary)
    {
        return dictionary_write(*receiver.object, name, value);
    }
    if (id == NativeURLLoader && core_name(name, "data"))
    {
        FVM_Value retained = value;
        const FVM_Result result = fvm_native_result(context, FVM_OK, &retained);
        if (result == FVM_OK)
        {
            receiver.object->indexed[DataValue] = retained;
        }
        return result;
    }
    if (id == NativeURLLoader && core_name(name, "dataFormat"))
    {
        FVM_Value format = value;
        const FVM_Result result = coerce(context, format, StringType);
        if (result == FVM_OK)
        {
            receiver.object->indexed[DataFormat] = format;
        }
        return result;
    }
    if (id == NativeURLStream && core_name(name, "endian"))
    {
        FVM_Value endian = value;
        const FVM_Result result = coerce(context, endian, StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!core_name(endian, "bigEndian") && !core_name(endian, "littleEndian"))
        {
            return raise_error(context, NativeArgumentError, "Invalid stream endian", 2008);
        }
        stream_bytes(context, *receiver.object)->little = core_name(endian, "littleEndian");
        return FVM_OK;
    }
    if (id == NativeURLStream && core_name(name, "objectEncoding"))
    {
        FVM_Value encoding = value;
        const FVM_Result result = coerce(context, encoding, UIntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (encoding.number != 0 && encoding.number != 3)
        {
            return raise_error(context, NativeArgumentError, "Invalid stream encoding", 2008);
        }
        stream_bytes(context, *receiver.object)->encoding = static_cast<unsigned int>(encoding.number);
        return FVM_OK;
    }
    if ((id == NativeSoundMixer || id == NativeMicrophone) && core_name(name, "soundTransform"))
    {
        return write_sound_transform(*context, id == NativeMicrophone ? receiver.object : 0, value);
    }
    if (id == NativeSoundMixer && core_name(name, "bufferTime"))
    {
        FVM_Value time = value;
        const FVM_Result result = coerce(context, time, IntType);
        if (result == FVM_OK)
        {
            context->avm1_sound_buffer_seconds = static_cast<long>(time.number);
        }
        return result;
    }
    const FVM_Result extra = id == NativeSound || id == NativeSoundChannel ?
        write_sound_service(context, receiver, id, name, value) : write_diagnostic(context, receiver, id, name, value);
    if (extra != FVM_NOT_FOUND)
    {
        return extra;
    }
    FVM_Value ignored;
    return read_service_data(context, receiver, id, name, ignored) == FVM_OK ?
        raise_error(context, NativeReferenceError, "Read-only service property", FVM_AVM2_READ_ONLY_ERROR) : FVM_NOT_FOUND;
}


/* EN: Return the declared member arity for a verified native data service.
 * RU: Вернуть заявленную арность члена нативной службы данных. */
size_t service_data_arity(FVM_Context *context, const FVM_Value &, GlobalNative id, const FVM_Value &name)
{
    if (id == NativeURLLoader || id == NativeURLStream)
    {
        if (core_name(name, "load") || core_name(name, "close"))
        {
            return core_name(name, "load") ? 1 : 0;
        }
        if (id == NativeURLStream && stream_read(name))
        {
            return byte_array_arity(name);
        }
    }
    if (id == NativeXmlParser)
    {
        return core_name(name, "startParse") ? 2 : core_name(name, "getNext") ? 1 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeSoundMixer)
    {
        if (core_name(name, "computeSpectrum"))
        {
            return 3;
        }
        if (core_name(name, "stopAll") || core_name(name, "areSoundsInaccessible"))
        {
            return 0;
        }
    }
    if (id == NativeStyleSheet)
    {
        return styles_arity(name);
    }
    return id == NativeSound || id == NativeSoundChannel ? sound_service_arity(context, id, name) : diagnostic_arity(id, name);
}


/* [GC:] EN: Dispatch a public constructor, guarding classes supplied by a native owner.
 * RU: Выполнить открытый конструктор, защищая классы, выдаваемые нативным владельцем. */
FVM_Result ServiceOperation::construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (id == NativeCamera || id == NativeMicrophone || id == NativeSharedObject || id == NativeSoundChannel ||
        id == NativeSoundMixer || id == NativeMorphShape || id == NativeAVM1Movie || id == NativeTextSnapshot ||
        id == NativeStaticText || id == NativeSecurity || id == NativeIME || id == NativeExternalInterface)
    {
        return raise_error(frame_.script_.context, NativeArgumentError, "Class has no public constructor",
                           FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
    }
    if (id == NativeSocket)
    {
        return SocketOperation(frame_).construct(count, args, out);
    }
    if (id == NativeVideo)
    {
        return construct_video(frame_.script_, count, args, out);
    }
    return id <= NativeMicrophone && id != NativeXmlParser ? legacy_construct(id, count, args, out) :
        data_construct(id, count, args, out);
}


/* [GC:] EN: Construct a data service with rooted defaults before starting optional I/O.
 * RU: Создать службу с удерживаемыми значениями перед необязательной загрузкой. */
FVM_Result ServiceOperation::data_construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeSound || id == NativeSoundChannel)
    {
        return construct_sound(id, count, args, out);
    }
    if (id >= NativeMorphShape)
    {
        return construct_diagnostic(id, count, args, out);
    }
    const size_t maximum = id == NativeResponder ? 2 : id == NativeURLLoader || id == NativeDictionary ? 1 : 0;
    if (count > maximum || (id == NativeResponder && !count))
    {
        return raise_error(context, NativeArgumentError, "Invalid data service constructor", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Result result = new_library_value(context, id, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object &receiver = *out.object;
    FVM_ObjectRootScope root(context, &receiver);
    if (id == NativeURLLoader || id == NativeURLStream)
    {
        receiver.indexed[DataValue] = object(0);
        fvm_value_string(&receiver.indexed[DataFormat], "text");
        receiver.indexed[DataCount] = number(0);
        receiver.indexed[DataTotal] = number(0);
        receiver.indexed[DataOperation] = object(0);
        fvm_value_boolean(&receiver.indexed[DataConnected], 0);
        if (id == NativeURLStream)
        {
            result = new_byte_array(frame_.script_, receiver.indexed[DataValue]);
        }
        else if (count && args[0].type != FVM_VALUE_NULL)
        {
            FVM_Value ignored;
            result = load_data(receiver, id, args[0], ignored);
        }
    }
    else if (id == NativeDictionary)
    {
        FVM_Value weak = count ? args[0] : object(0);
        result = coerce(context, weak, BooleanType);
        receiver.indexed[LibraryFirst] = weak;
    }
    else if (id == NativeResponder)
    {
        for (size_t i = 0; i < count; ++i)
        {
            FVM_Value callback = args[i];
            result = frame_.coerce_operand(callback, FunctionType, FVM_AVM2_NO_CLASS);
            if (result != FVM_OK)
            {
                return result;
            }
            receiver.indexed[LibraryFirst + i] = callback;
        }
        result = fvm_object_define_method_rooted(context, &receiver, "onResult", responder_callback<LibraryFirst>, 0, 0);
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, &receiver, "onStatus", responder_callback<LibrarySecond>, 0, 0);
        }
    }
    return result;
}


/* [GC:] EN: Capture the URL and lifetime in the owner queue without reading VFS.
 * RU: Зафиксировать URL и срок жизни в очереди владельца без чтения VFS. */
FVM_Result ServiceOperation::load_data(FVM_Object &receiver, GlobalNative id, const FVM_Value &request, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    if (!loader_instance(context, URLRequestType, request))
    {
        return raise_error(context, NativeTypeError, "Expected URLRequest", FVM_AVM2_COERCION_ERROR);
    }
    fvm_detail::vector<FVM_Value> roots(2);
    FVM_ValueVectorRootScope keep(context, roots);
    FVM_Result result = url_request_vfs_path(*request.object, roots[0]);
    if (result == FVM_OK)
    {
        result = new_byte_array(script, roots[1]);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const bool streaming = id == NativeURLStream;
    if (streaming)
    {
        const ByteArray &prior = *stream_bytes(context, receiver);
        ByteArray &buffer = *local_byte_array(context, roots[1]);
        buffer.little = prior.little;
        buffer.encoding = prior.encoding;
        buffer.read_end = 0;
    }
    result = enqueue_load(script, &receiver, roots[0], roots[1].object, streaming ? URLStreamLoad : URLDataLoad);
    if (result == FVM_OK)
    {
        receiver.indexed[DataCount] = number(0);
        receiver.indexed[DataTotal] = number(0);
        receiver.indexed[DataValue] = streaming ? roots[1] : object(0);
        fvm_value_boolean(&receiver.indexed[DataConnected], false);
        fvm_value_undefined(&out);
    }
    return result;
}


/* [GC:] EN: Route a supported data operation after binding its actual receiver.
 * RU: Выполнить операцию службы данных с фактическим получателем. */
FVM_Result ServiceOperation::data_call(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, size_t count,
                                      const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeURLLoader || id == NativeURLStream)
    {
        if (core_name(name, "load") && count == 1)
        {
            return load_data(*receiver.object, id, args[0], out);
        }
        if (core_name(name, "close") && !count)
        {
            close_data(*receiver.object, id);
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        if (id == NativeURLStream && stream_read(name))
        {
            return ByteArrayOperation(frame_).method(*stream_bytes(context, *receiver.object), name, count, args, out);
        }
    }
    if (id == NativeSoundMixer && core_name(name, "stopAll") && !count)
    {
        return fvm_stop_all_sounds(context, 0, 0, 0, &out, 0);
    }
    if (id == NativeSoundMixer)
    {
        if (core_name(name, "computeSpectrum"))
        {
            return call_spectrum(true, count, args, out);
        }
        if (core_name(name, "areSoundsInaccessible"))
        {
            return call_spectrum(false, count, args, out);
        }
    }
    if (id == NativeStyleSheet)
    {
        return call_styles(frame_, frame_.script_, *receiver.object, name, count, args, out);
    }
    if (id == NativeXmlParser)
    {
        return parse_tokens(*receiver.object, name, count, args, out);
    }
    return id == NativeSound || id == NativeSoundChannel ?
        call_sound(receiver, id, name, count, args, out) : call_diagnostic(id, name, count, args, out);
}
}
