/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve visible qualified definitions in an application-domain plan.
 * RU: Разрешать видимые квалифицированные определения в плане домена приложений.
 */


/* EN: Match a public class through the calling script's visible frame.
 * RU: Найти публичный класс в пределах видимых кадров скрипта. */
static FVM_Result visible_class(const FVM_AVM2Movie &domain, const FVM_Value &package, const FVM_Value &local,
                                FVM_ExecutionWorkScope &work, size_t &index)
{
    index = FVM_AVM2_NO_CLASS;
    for (size_t i = 0; i < domain.classes.size(); ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Class &klass = domain.classes[i];
        if (klass.public_name && klass.entry < domain.visible && same(package,klass.package) && same(local,klass.name))
        {
            index = i;
            break;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See reflection.hpp. / См. reflection.hpp. */
FVM_Result construct_visible_instance(FVM_AVM2Movie &domain, const char *name, size_t count, const FVM_Value *args,
                                      size_t available, unsigned int depth, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Value text, package, local;
    fvm_value_string(&text,name);
    split(text,package,local);
    size_t index = 0;
    FVM_Result result = visible_class(domain,package,local,work,index);
    if (result != FVM_OK || index == FVM_AVM2_NO_CLASS)
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    const Class &klass = domain.classes[index];
    const ScriptState &state = domain.entries[klass.entry].state;
    if (klass.interface_type || klass.base != NativeObject || !state.ready || state.initializing ||
        state.fault != FVM_OK || klass.scope.empty() || class_index(domain,klass.scope.back()) != index)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *root = 0;
    result = private_object(domain.library,"root",root);
    if (result != FVM_OK)
    {
        return result;
    }
    Script script(domain.owner,domain,klass.entry,root,work);
    return construct_class_value(script,domain,index,klass.scope.back(),count,args,available,depth,out);
}


/* [GC:] EN/RU: See reflection.hpp. / См. reflection.hpp. */
FVM_Result lookup_definition(Script &script, FVM_AVM2Movie *domain, const FVM_Value &text, bool probe,
                             size_t available, unsigned int depth, FVM_Value &out)
{
    FVM_Value package, local;
    split(text, package, local);
    if (domain)
    {
        size_t index = 0;
        FVM_Result found = visible_class(*domain,package,local,script.work,index);
        if (found != FVM_OK)
        {
            return found;
        }
        if (index != FVM_AVM2_NO_CLASS)
        {
            const Class &klass = domain->classes[index];
            FVM_Result result;
            if (probe)
            {
                fvm_value_boolean(&out, 1);
                return FVM_OK;
            }
            FVM_Object *root = script.root;
            if (domain != &script.movie && private_object(domain->library, "root", root) != FVM_OK)
            {
                return FVM_NOT_FOUND;
            }
            Script owner(script.context, *domain, klass.entry, root, script.work);
            // EN: A reflected class can belong to a lazy script with no global object yet.
            // RU: Класс из рефлексии может принадлежать ленивому скрипту без глобального объекта.
            result = owner.initialize(available, depth);
            if (result != FVM_OK)
            {
                return result;
            }
            if (!klass.scope.empty())
            {
                out = klass.scope.back();
                return FVM_OK;
            }
        }
        const Property *binding = 0;
        FVM_Result result = public_global_trait(script.work, *domain, package, local, binding);
        if (result != FVM_OK)
        {
            return result;
        }
        if (binding && (binding->binding == SlotBinding || binding->binding == MethodBinding))
        {
            if (probe)
            {
                fvm_value_boolean(&out, true);
                return FVM_OK;
            }
            FVM_Object *root = script.root;
            if (domain != &script.movie && private_object(domain->library, "root", root) != FVM_OK)
            {
                return FVM_NOT_FOUND;
            }
            Script owner(script.context, *domain, binding->entry, root, script.work);
            result = owner.initialize(available, depth);
            if (result != FVM_OK)
            {
                return result;
            }
            return binding->binding == SlotBinding ? owner.get(binding->target, out) :
                bind_method(owner, binding->target, owner.global(), out);
        }
    }
    Name name = Name();
    name.public_member = fvm_value_string_size(&package) == 0;
    builtins(local, package_flags(FVM_ABC_PACKAGE_NS, package), name);
    if (name.native == NoNative || !native_version_allowed(name.native, script.movie.swf_version, script.movie.api_profile) ||
        !(name.builtin_type || builtin_class_defined(name.native) ||
        global_function(name.native) || name.native == NativeInfinity || name.native == NativeNaN ||
        name.native == NativeUndefined || library_namespace(name.native)))
    {
        return FVM_NOT_FOUND;
    }
    if (probe)
    {
        fvm_value_boolean(&out, 1);
        return FVM_OK;
    }
    return script.read_class(name.native, out);
}
