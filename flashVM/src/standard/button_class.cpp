/* Copyright (c) 2026 bhgv
 * EN: AVM1 Button identity and shared display accessors for timeline buttons.
 * RU: Класс AVM1 Button и общие свойства сцены для кнопок шкалы.
 */
#include "movieclip_button.hpp"
#include "movieclip_effects.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/property.h"

namespace
{
using namespace fvm_movieclip_storage;

const char button_prototype_key[] = "$authoredButtonPrototype"; /* Prototype retained by MovieClip.prototype. */
const unsigned long constructor_id = 4970;                     /* Stable graph callback ID for Button. */


/* [GC:] EN: Construct a plain script instance with no authored display definition.
 * RU: Создать обычный объект скрипта без авторского описания кнопки на сцене. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out,
    void *userdata)
{
    FVM_Object *prototype = 0, *instance = 0;
    FVM_Result result = private_object(static_cast<FVM_Object *>(userdata), "prototype", prototype);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &instance);
    }
    if (result == FVM_OK)
    {
        instance->prototype = prototype;
        *out = object(instance);
    }
    return result;
}
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_Result fvm_button_stage(FVM_Context *context, Properties &globals)
{
    FVM_Object *function = 0, *base = 0, *movieclip = 0, *klass = 0, *prototype = 0;
    if (private_object(globals["Function"].object, "prototype", function) != FVM_OK ||
        private_object(globals["Object"].object, "prototype", base) != FVM_OK ||
        private_object(globals["MovieClip"].object, "prototype", movieclip) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    klass->prototype = function;
    prototype->prototype = base;
    klass->properties["prototype"] = object(prototype);
    klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
    prototype->properties["constructor"] = object(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    const char *const accessors[] = {
        "_parent", "_root", "_target", "_quality", "_highquality", "_url", "_width", "_height", "_xmouse", "_ymouse"};
    for (size_t i = 0; i < sizeof(accessors) / sizeof(accessors[0]); ++i)
    {
        const char *key = accessors[i];
        prototype->accessors[key] = movieclip->accessors.find(key)->second;
        prototype->attributes[key] = movieclip->attributes.find(key)->second;
    }
    const char *const methods[] = {"getDepth", "setMask", "hitTest"};
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        const char *key = methods[i];
        prototype->methods[key] = movieclip->methods.find(key)->second;
        prototype->attributes[key] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
    prototype->attributes["setMask"] |= FVM_MOVIECLIP_SET_MASK_VERSION_ATTRIBUTE;
    fvm_movieclip_bind_blend_mode(prototype);
    FVM_NativeEntry entry;
    entry.callback = construct;
    entry.root = klass;
    entry.userdata = klass;
    klass->constructable = klass->invocable = entry;
    movieclip->properties[button_prototype_key] = object(prototype);
    movieclip->attributes[button_prototype_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    globals["Button"] = object(klass);
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
void fvm_button_set_prototype(FVM_Object *clip)
{
    unsigned int version = 0;
    FVM_Object *prototype = 0;
    if (clip->prototype && private_object(clip->prototype, button_prototype_key, prototype) == FVM_OK &&
        fvm_movieclip_movie_version(clip->owner, clip, &version) == FVM_OK && version >= 6)
    {
        clip->prototype = prototype;
    }
}


/* EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
unsigned long fvm_button_callback_id(FVM_NativeFunction callback)
{
    return callback == construct ? constructor_id : 0;
}


/* EN/RU: See movieclip_button.hpp. / См. movieclip_button.hpp. */
FVM_NativeFunction fvm_button_callback_from_id(unsigned long id)
{
    return id == constructor_id ? construct : 0;
}
