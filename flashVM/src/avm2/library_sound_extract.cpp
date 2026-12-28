/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt the common PCM extractor to an admitted Sound and managed ByteArray.
 * RU: Связать общий PCM-экстрактор с разрешённым Sound и управляемым ByteArray.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "library_sound_extract.hpp"
#include "library_sound_id3.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/numeric_constants.h"
#include "../core/object_root_scope.hpp"
#include "../standard/linked_sound_external.hpp"
#include "../swf/format_constants.h"
#include "flashvm/sound_pcm_extract.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Validate a nonnegative Number before truncating to a bounded unsigned frame index.
 * RU: Проверить неотрицательное Number перед усечением до ограниченного номера кадра. */
bool valid_frames(double value)
{
    return value >= 0 && value <= FVM_UINT32_MASK;
}
}


/* EN/RU: See library_sound_extract.hpp. / См. library_sound_extract.hpp. */
bool sound_extract_member(const FVM_Value &name)
{
    return core_name(name, "extract");
}


/* EN/RU: See library_sound_extract.hpp. / См. library_sound_extract.hpp. */
bool sound_extract_supported(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && movie->swf_version >= FVM_SWF_VERSION_10;
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result ServiceOperation::call_sound_extract(const FVM_Value &receiver, size_t count,
                                                const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    if (!sound_extract_supported(context))
    {
        return raise_error(context, NativeReferenceError, "Sound.extract requires SWF 10", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count < 2 || count > 3)
    {
        return raise_error(context, NativeArgumentError, "Invalid Sound.extract arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value target = args[0];
    FVM_Value length = args[1];
    FVM_Value first = count == 3 ? args[2] : number(-1);
    FVM_Result result = frame_.coerce_operand(target, ByteArrayType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    ByteArray *bytes = byte_array(context, target);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "Sound.extract target is null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }

    /* [GC:] EN: The numeric coercions can call guest code, including Sound.load
     * and ByteArray mutations. Root the buffer and inspect all state afterwards.
     * RU: Числовые приведения могут вызвать скрипт, включая Sound.load и изменение
     * ByteArray. Удерживать буфер, получить состояние после приведений. */
    FVM_ObjectRootScope keep_target(context, target.object);
    result = frame_.coerce_operand(length, NumberType, FVM_AVM2_NO_CLASS);
    if (result == FVM_OK)
    {
        result = frame_.coerce_operand(first, NumberType, FVM_AVM2_NO_CLASS);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!valid_frames(length.number) || (first.number != -1 && !valid_frames(first.number)))
    {
        return raise_error(context, NativeRangeError, "Invalid Sound.extract frame range", FVM_AVM2_BYTES_RANGE_ERROR);
    }

    FVM_Object &sound = *receiver.object;
    FVM_Object *native = load_object(&sound, LibraryFirst);
    FVM_ScriptSoundRequest source = {};
    out = number(0);
    if (!fvm_linked_sound::external_pcm(native, source))
    {
        return FVM_OK;
    }
    result = sound_pcm_access(*native, script.root);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Value previous = load_slot(&sound, LibrarySixth);
    const size_t start = static_cast<size_t>(first.number == -1 ?
        (previous.type == FVM_VALUE_NUMBER ? previous.number : 0) : first.number);
    size_t pairs = 0;
    const size_t requested = static_cast<size_t>(length.number);

    /* EN: Query the exact EOF-clamped count before changing either cursor.
     * RU: Запросить точное ограниченное EOF число пар до изменения позиций. */
    result = fvm_sound_pcm_extract(source.pcm, source.pcm_frames, source.pcm_rate,
        source.pcm_channels, start, requested, bytes->little, 0, 0, &pairs);
    if (result != FVM_OK)
    {
        return result;
    }
    if (pairs)
    {
        const size_t limit = byte_array_limit(script);
        if (bytes->position > limit || pairs > (limit - bytes->position) / FVM_SOUND_EXTRACT_FRAME_BYTES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t size = pairs * FVM_SOUND_EXTRACT_FRAME_BYTES;
        const size_t end = bytes->position + size;
        result = charge_byte_array(script, size);
        if (result != FVM_OK)
        {
            return result;
        }
        {
            ByteArrayWriteAccess access(*bytes);
            Bytes &data = access.data();
            if (end > data.size())
            {
                result = access.resize(script, end);
                if (result != FVM_OK)
                {
                    return result;
                }
            }

            /* EN: Geometry validated by the first native call, exact capacity and
             * no guest callback. Protect conversion and cursor in the same scope.
             * RU: Геометрия проверена первым нативным вызовом, ёмкость точна и
             * нет гостевого callback. Преобразование и курсор в одной области. */
            size_t written = 0;
            result = fvm_sound_pcm_extract(source.pcm, source.pcm_frames, source.pcm_rate,
                source.pcm_channels, start, pairs, bytes->little, data.begin() + bytes->position, size, &written);
            if (result != FVM_OK)
            {
                return result;
            }
            bytes->position = end;
        }
    }
    sound.indexed[LibrarySixth] = number(static_cast<double>(start + pairs));
    out = number(static_cast<double>(pairs));
    return FVM_OK;
}
}
