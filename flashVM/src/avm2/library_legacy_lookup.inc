/* Copyright (c) 2026 bhgv
 * EN: Look up a shared service member with the active caller's version gates.
 * RU: Искать член общей службы с учётом версии активного вызывающего фильма.
 */
/* EN: The exact AS3 spelling with argument and assignment policies.
 * RU: Точное имя AS3 и ограничения числа аргументов и записи. */
struct Member
{
    GlobalNative id; /* Declaring class. */
    const char *name; /* Public name in AS3. */
    bool static_member; /* Select the class instead of an instance. */
    bool method; /* Value false denotes a property. */
    Type write_type; /* AnyType denotes a read-only property. */
    unsigned int minimum; /* Required operands. */
    unsigned int maximum; /* Maximum operands, 255 for rest arguments. */
};

#define READ(id, name) {id, name, false, false, AnyType, 0, 0}
#define SREAD(id, name) {id, name, true, false, AnyType, 0, 0}
#define FIELD(id, name, type) {id, name, false, false, type, 0, 0}
#define METHOD(id, name, min, max) {id, name, false, true, AnyType, min, max}
#define STATIC(id, name, min, max) {id, name, true, true, AnyType, min, max}
#include "library_legacy_members.inc"
#undef STATIC
#undef METHOD
#undef FIELD
#undef SREAD
#undef READ


/* EN: Match an allowed member without consulting guest-defined properties.
 * RU: Найти разрешённый член без обращения к свойствам кода гостя. */
const Member *find_member(FVM_Context *context, GlobalNative id, bool static_member, const FVM_Value &name)
{
    if ((id == NativeCamera || id == NativeMicrophone) && static_member && core_name(name, "permissionStatus"))
    {
        const FVM_AVM2Movie *caller = fvm_avm2_domain_plan(context->avm2_calling_movie);
        if (!caller || !fvm_air::retained(caller->swf_version))
        {
            return 0;
        }
    }
    if (id == NativeMicrophone && static_member && core_name(name, "getEnhancedMicrophone") &&
        !enhanced_microphone_admitted(context))
    {
        return 0;
    }
    if (id == NativeFileReference && file_load_member(name) &&
        !file_load_supported(context))
    {
        return 0;
    }
    if (id == NativeNetStream && !static_member && core_name(name, "dispose") &&
        !net_stream_dispose_admitted(context))
    {
        return 0;
    }
    for (const Member *entry = LegacyMembers; entry->name; ++entry)
    {
        if ((entry->id == id || (id == NativeXmlDocument && entry->id == NativeXmlNode)) &&
            entry->static_member == static_member && core_name(name, entry->name))
        {
            return entry;
        }
    }
    return 0;
}
