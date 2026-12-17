/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply the ActionScript master transform to the owner's mixed PCM.
 * RU: Применить общее преобразование ActionScript к PCM микшера владельца.
 */
#include "library_mixer.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/linked_sound_completion.hpp"
#include <cfloat>
#include <cstring>

namespace
{
const char *const Fields[] = {"volume", "leftToLeft", "rightToLeft", "leftToRight", "rightToRight"};


/* EN: Convert the profile to the native mixer's left/right matrix.
 * RU: Преобразовать профиль в стереоматрицу микшера. */
void master_request(const double *profile, FVM_ScriptSoundRequest &request)
{
    request.operation = FVM_SCRIPT_SOUND_MASTER;
    for (size_t i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        const double gain = profile[0] * profile[i + 1];
        request.effective_gains[i] = gain >= -DBL_MAX && gain <= DBL_MAX ? gain : 0;
    }
}
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" int fvm_script_sound_has_master(const FVM_Context *context)
{
    return context && context->avm2_domains;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" void fvm_script_sound_init_master(const FVM_Context *context, FVM_SWFSoundMixer *mixer)
{
    FVM_ScriptSoundRequest request = {};
    master_request(context->script_sound_master, request);
    fvm_script_sound_mixer_control(mixer, &request);
}


namespace fvm_avm2
{
/* [GC:] EN/RU: See library_mixer.hpp. / См. library_mixer.hpp. */
FVM_Result read_master_transform(FVM_Context &context, FVM_Value &out)
{
    FVM_Result result = construct_record(&context, NativeSoundTransform, 0, 0, out);
    FVM_ObjectRootScope retained(&context, result == FVM_OK ? out.object : 0);
    for (size_t i = 0; result == FVM_OK && i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        FVM_Value key;
        fvm_value_string(&key, Fields[i]);
        result = write_record(&context, out, key, fvm_movieclip_storage::number(context.script_sound_master[i]));
    }
    return result;
}


/* [GC:] EN/RU: See library_mixer.hpp. / См. library_mixer.hpp. */
FVM_Result write_master_transform(FVM_Context &context, const FVM_Value &value)
{
    if (record_value_id(&context, value) != NativeSoundTransform)
    {
        return raise_error(&context, NativeTypeError, "Expected SoundTransform",
                           value.type == FVM_VALUE_NULL ? FVM_AVM2_DISPLAY_NULL_ARGUMENT : FVM_AVM2_COERCION_ERROR);
    }
    double profile[sizeof(Fields) / sizeof(*Fields)];
    for (size_t i = 0; i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        FVM_Value key, scalar;
        fvm_value_string(&key, Fields[i]);
        const FVM_Result result = read_record(&context, value, key, scalar);
        if (result != FVM_OK)
        {
            return result;
        }
        profile[i] = scalar.number;
    }
    FVM_ScriptSoundRequest request = {};
    master_request(profile, request);
    const FVM_Result result = fvm_linked_sound_deliver(&context, context.swf_root, request);
    if (result == FVM_OK)
    {
        std::memcpy(context.script_sound_master, profile, sizeof(profile));
    }
    return result;
}
}
