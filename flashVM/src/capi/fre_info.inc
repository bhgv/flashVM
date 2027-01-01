/* Copyright (c) 2027 bhgv
 * [GC:] EN: Keep AIR extension information on the pinned owner sentinel.
 * RU: Хранить сведения о расширении AIR на закреплённом маркере владельца.
 */


/* EN/RU: See fre_verified.h / См. fre_verified.h. */
extern "C" FVM_Result fvm_fre_open_verified(FVM_Context *owner, const FVM_FREBinding *binding,
    const ANE_Display *fields, size_t limit, FVM_FREExtension **out)
{
    try
    {
        fvm_detail::string version(binding->version.data, binding->version.size);
        fvm_detail::string name(fields->name.data, fields->name.size);
        fvm_detail::string about(fields->description.data, fields->description.size);
        fvm_detail::string copyright(fields->copyright.data, fields->copyright.size);
        fvm_detail::string identity(binding->id.data, limit ? binding->id.size : 0);
        FVM_FREExtension *extension = 0;
        const FVM_Result status = limit ?
            fvm_fre_extension_defer(owner, identity.c_str(), limit, binding->open, binding->close, &extension) :
            fvm_fre_extension_open(owner, binding->open, binding->close, &extension);
        if (status == FVM_OK)
        {
            extension->version.swap(version);
            extension->name.swap(name);
            extension->about.swap(about);
            extension->copyright.swap(copyright);
            *out = extension;
        }
        return status;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


static const unsigned long InfoSlot = 0; /* Sentinel child / Потомок маркера. */


/* [GC:] EN: Copy registration text into managed storage of a rooted info
 * value. Skip absent versions without inventing a descriptor value.
 * RU: Скопировать текст в управляемое поле удерживаемого объекта.
 * При отсутствии версии из дескриптора оставить null. */
static FVM_Result info_text(FVM_Object *info, unsigned long slot, const char *text)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_NULL;
    if (*text)
    {
        const FVM_Result status = fvm_native_result(info->owner, fvm_value_string(&value, text), &value);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    info->indexed[slot] = value;
    return FVM_OK;
}


/* [GC:] EN/RU: See avm2/fre_status.hpp. / См. avm2/fre_status.hpp. */
FVM_Result fvm_fre_air_info(FVM_Context *owner, const FVM_Value &identity, FVM_Value &out)
{
    if (!available(owner) || identity.type != FVM_VALUE_STRING || identity.metatable ||
        !extension_identity(identity.string, fvm_value_string_size(&identity)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREExtension *ext = published_extension(owner, identity.string, fvm_value_string_size(&identity));
    if (!ext)
    {
        fvm_value_undefined(&out);
        out.type = FVM_VALUE_NULL;
        return FVM_OK;
    }
    if (const FVM_Value *cached = ext->sentinel->indexed.get(InfoSlot))
    {
        out = *cached;
        return FVM_OK;
    }
    try
    {
        FVM_Value info;
        FVM_Result result = fvm_avm2::new_library_value(owner, fvm_avm2::NativeExtensionInfo, info);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope root(owner, info.object);
        result = info_text(info.object, fvm_avm2::LibraryFirst, ext->identity);
        if (result == FVM_OK)
        {
            result = info_text(info.object, fvm_avm2::LibrarySecond, ext->version.c_str());
        }
        if (result == FVM_OK)
        {
            result = info_text(info.object, fvm_avm2::LibraryFourth, ext->name.c_str());
        }
        if (result == FVM_OK)
        {
            result = info_text(info.object, fvm_avm2::LibraryFifth, ext->about.c_str());
        }
        if (result == FVM_OK)
        {
            result = info_text(info.object, fvm_avm2::LibrarySixth, ext->copyright.c_str());
        }
        if (result == FVM_OK)
        {
            fvm_value_boolean(&info.object->indexed[fvm_avm2::LibraryThird], ext->delayed);
            ext->sentinel->indexed[InfoSlot] = info;
            out = info;
        }
        return result;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See avm2/fre_status.hpp. / См. avm2/fre_status.hpp. */
FVM_Result fvm_fre_air_info_state(FVM_Context *owner, FVM_Object *info, bool load, FVM_Value &out)
{
    if (!available(owner) || !info || info->owner != owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (FVM_FREExtension *ext = owner->fre_extensions; ext; ext = ext->published_next)
    {
        const FVM_Value *cached = ext->sentinel->indexed.get(InfoSlot);
        if (cached && cached->type == FVM_VALUE_OBJECT && cached->object == info)
        {
            return extension_state(ext, load, out);
        }
    }
    fvm_value_boolean(&out, 0);
    return FVM_OK;
}
