/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve exact class identities and their retained lexical scopes.
 * RU: Разрешать точные объекты классов и их удерживаемые лексические области.
 */


/* EN: Read the verified capture count of an alternate token. The primary
 * token's scope lives in the plan.
 * RU: Прочитать длину захвата дополнительного класса. Захват основного
 * объекта класса хранится в плане. */
static size_t alternate_scope_count(const FVM_Object &token)
{
    const FVM_Value count = load_slot(&token, FVM_AVM2_CLASS_CAPTURE_COUNT_SLOT);
    return count.type == FVM_VALUE_NUMBER ? static_cast<size_t>(count.number) : 0;
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
size_t class_index(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    FVM_Object *klass = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    if (!klass || klass->owner != movie.owner || klass->resource_kind != FVM_RESOURCE_AVM2_CLASS ||
        !klass->resource_result_valid || klass->resource_result.type != FVM_VALUE_OBJECT ||
        klass->resource_result.object != movie.resource)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const Slots::const_iterator index = klass->indexed.find(FVM_AVM2_CLASS_INDEX_SLOT);
    if (index == klass->indexed.end() || index->second.type != FVM_VALUE_NUMBER)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const double n = index->second.number;
    if (!(n >= 0 && n < movie.classes.size()) || std::floor(n) != n)
    {
        return FVM_AVM2_NO_CLASS;
    }
    const size_t slot = static_cast<size_t>(n);
    const Class &declared = movie.classes[slot];
    return !declared.scope.empty() && (declared.scope.back().object == klass || alternate_scope_count(*klass)) ?
        slot : FVM_AVM2_NO_CLASS;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Object *class_base_token(const FVM_AVM2Movie &movie, size_t index, const FVM_Object &token)
{
    const Class &klass = movie.classes[index];
    const Class *base = klass.base_class != FVM_AVM2_NO_CLASS ? &movie.classes[klass.base_class] :
        klass.external_base.movie ? &klass.external_base.movie->classes[klass.external_base.index] : 0;
    if (!base)
    {
        return 0;
    }
    if (FVM_Object *stored = load_object(&token, FVM_AVM2_CLASS_BASE_TOKEN_SLOT))
    {
        return stored;
    }
    return base->scope.empty() ? 0 : base->scope.back().object;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Object *instance_class_token(const FVM_AVM2Movie &movie, const Instance &receiver, size_t index)
{
    FVM_Object *token = receiver.storage ? receiver.storage->resource_result.object : 0;
    for (size_t current = receiver.index; token && current != FVM_AVM2_NO_CLASS;
         current = movie.classes[current].base_class)
    {
        if (current == index)
        {
            return token;
        }
        token = class_base_token(movie, current, *token);
    }
    return 0;
}


/* [GC:] EN: Identify the declaring token of a static or instance method on receiver.
 * RU: Определить объект класса, объявившего статический метод или метод экземпляра receiver. */
static FVM_Object *method_class_token(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &receiver)
{
    const Method &method = movie.methods[index];
    if (method.static_member)
    {
        return class_index(movie, receiver) == method.klass ? receiver.object : 0;
    }
    return instance_class_token(movie, instance(movie, receiver), method.klass);
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
const FVM_Value *class_method_scope(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &receiver,
                                    fvm_detail::vector<FVM_Value> &storage, size_t &count)
{
    FVM_Object *token = method_class_token(movie, index, receiver);
    count = 0;
    if (!token)
    {
        return 0;
    }
    const Class &klass = movie.classes[movie.methods[index].klass];
    if (klass.scope.back().object == token)
    {
        count = klass.scope.size();
        return klass.scope.begin();
    }
    count = alternate_scope_count(*token);
    storage.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        storage[i] = load_slot(token, FVM_AVM2_CLASS_CAPTURE_FIRST_SLOT + i);
    }
    return storage.begin();
}


/* EN/RU: See instance.hpp. / См. instance.hpp. */
bool class_method_receiver(const FVM_AVM2Movie &movie, size_t index, const FVM_Value &receiver)
{
    const Method &method = movie.methods[index];
    const Class &klass = movie.classes[method.klass];
    if (klass.scope.empty() || index == klass.static_init || index == klass.instance_init)
    {
        return false;
    }
    FVM_Object *token = method_class_token(movie, index, receiver);
    return token && method.outer_required <= (token == klass.scope.back().object ?
        klass.scope.size() : alternate_scope_count(*token));
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result allocate_class(FVM_AVM2Movie &movie, size_t index, size_t count, size_t available, FVM_Object *&out)
{
    Class &klass = movie.classes[index];
    const bool primary = klass.scope.empty();
    const size_t scope_bytes = count * (primary ? sizeof(FVM_Value) : sizeof(Slots::entry));
    if (movie.state_bytes > available || scope_bytes > available - movie.state_bytes ||
        klass.statics.field_count > (available - movie.state_bytes - scope_bytes) / sizeof(Slots::entry))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_object_create(movie.owner, &out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(movie.owner, out);
    out->resource_kind = FVM_RESOURCE_AVM2_CLASS;
    out->resource_result = object(movie.resource);
    out->resource_result_valid = true;
    out->indexed[FVM_AVM2_CLASS_INDEX_SLOT] = number(static_cast<double>(index));
    if (primary)
    {
        klass.scope.resize(count);
        store_class_scope(movie, index, count - 1, object(out));
        movie.state_bytes += scope_bytes + klass.statics.field_count * sizeof(Slots::entry);
    }
    else
    {
        out->indexed[FVM_AVM2_CLASS_CAPTURE_COUNT_SLOT] = number(static_cast<double>(count));
    }
    return FVM_OK;
}
