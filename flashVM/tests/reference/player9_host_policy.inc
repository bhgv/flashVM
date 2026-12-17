/* Copyright (c) 2026 bhgv
 * EN: Drive typed ExternalInterface values through the actual owner callback.
 * RU: Передать типизированные значения ExternalInterface через обработчик владельца.
 */


/* [GC:] EN: Admit explicit names and return counted, independently checked host results.
 * RU: Допустить явные имена и вернуть проверенные результаты вызовов хоста. */
FVM_Result fixture_container(FVM_Context *context, unsigned int operation, const char *source, const char *name,
    unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    if (std::strcmp(source, "https://container.test/fixture.swf"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (operation == FVM_AVM1_EXTERNAL_REGISTER)
    {
        return !std::strcmp(name, "plus") || !std::strcmp(name, "fault") ||
            !std::strcmp(name, "marshal") || !std::strcmp(name, "discarded") ?
            FVM_OK : FVM_NOT_FOUND;
    }
    if (!std::strcmp(name, "double") && count == 1 && args[0].type == FVM_VALUE_NUMBER && args[0].number == 21)
    {
        fvm_value_number(out, 42);
        return FVM_OK;
    }
    if (!std::strcmp(name, "fault") && !count)
    {
        FVM_Value thrown;
        fvm_value_string(&thrown, "host error");
        return fvm_exception_raise(context, &thrown);
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Resolve the old movie through the Loader library reader.
 * RU: Разрешить старый фильм через поставщика библиотеки Loader. */
FVM_Result fixture_legacy_movie(const char *base, const char *path, FVM_SWFLibrarySource *source, void *requests)
{
    static const unsigned char movie[] = {70, 87, 83, 6, 23, 0, 0, 0, 96, 0, 50, 0, 0, 37,
        128, 0, 12, 1, 0, 64, 0, 0, 0};
    if (std::strcmp(base, "https://container.test/fixture.swf") || std::strcmp(path, "legacy.swf"))
    {
        return FVM_NOT_FOUND;
    }
    source->location = "https://container.test/legacy.swf";
    source->bytes = movie;
    source->size = sizeof(movie);
    ++*static_cast<unsigned int *>(requests);
    return FVM_OK;
}


/* EN: Confirm the container can suppress or retrieve the same callback exception.
 * RU: Проверить, что контейнер может подавить или получить то же исключение обработчика. */
bool fixture_callback_fault(FVM_Context *context)
{
    FVM_Value answer;
    if (fvm_avm1_external_invoke(context, "fault", 0, 0, &answer) != FVM_OK || answer.type != FVM_VALUE_NULL ||
        fvm_avm1_external_invoke(context, "marshal", 0, 0, &answer) != FVM_OK ||
        fvm_avm1_external_invoke(context, "fault", 0, 0, &answer) != FVM_EXCEPTION)
    {
        return false;
    }
    FVM_Value thrown, id;
    return fvm_exception_get(context, &thrown) == FVM_OK && thrown.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, thrown.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == 73 && fvm_exception_clear(context) == FVM_OK;
}


/* EN: Inspect the endpoint selection for two origins and both matching and unrelated destinations.
 * RU: Сверить выбор адреса для двух источников и подходящего либо другого назначения. */
bool fixture_socket_policy(FVM_Context *context)
{
#ifdef OS_PORTS
    fvm_connections::Origin source;
    source.domain = "container.test";
    source.remote = true;
    source.secure = true;
    source.version = 9;
    const FVM_XmlSocketPolicyProbe registered = fvm_connections::xml_socket_policy_probes(context, source, "policy.test");
    const FVM_XmlSocketPolicyProbe other = fvm_connections::xml_socket_policy_probes(context, source, "other.test");
    source.secure = false;
    const FVM_XmlSocketPolicyProbe insecure = fvm_connections::xml_socket_policy_probes(context, source, "policy.test");
    return registered.count == 1 && registered.ports[0] == 4321 && !other.count && !insecure.count;
#else
    (void)context;
    return true;
#endif
}


/* EN: Check both directions of the bridge and compare a completely unbound context.
 * RU: Сверить оба направления моста и сравнить с контекстом без контейнера. */
bool host_policy(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool bound)
{
    unsigned int requests = 0;
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "https://container.test/fixture.swf");
    if (result == FVM_OK)
    {
        result = fvm_swf_set_library_reader(movie.context, "https://container.test/fixture.swf", fixture_legacy_movie,
            &requests);
    }
    if (result == FVM_OK && bound)
    {
        result = fvm_avm1_set_external_host(movie.context, fixture_container, 0);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK && bound)
    {
        FVM_Value arg, answer;
        fvm_value_number(&arg, 42);
        result = fvm_avm1_external_invoke(movie.context, "plus", 1, &arg, &answer);
        if (result != FVM_OK || answer.type != FVM_VALUE_NUMBER || answer.number != 43 ||
            fvm_avm1_external_invoke(movie.context, "discarded", 0, 0, &answer) != FVM_NOT_FOUND ||
            !fixture_callback_fault(movie.context))
        {
            result = FVM_ERROR;
        }
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *const connected[] = {"external true true false", "host reply 42", "host fault suppressed true",
        "host fault host error", "marshalling false"};
    const char *const absent[] = {"external false true false", "unavailable call 2067", "unavailable callback 2067",
        "marshalling true"};
    const char *const common[] = {
        "ime default UNKNOWN true", "ime requested true true", "ime disabled false",
        "ime mode 2063 UNKNOWN", "ime null 2007", "ime composition 2063", "ime convert 2063",
        "legacy default false", "legacy blocked 2111 true true", "policy null 2007", "policy queued",
        "legacy VFS blocked true true",
        "legacy allowed true false"};
    const char *const *prefix = bound ? connected : absent;
    const size_t count = bound ? sizeof(connected) / sizeof(*connected) : sizeof(absent) / sizeof(*absent);
    std::vector<const char *> expected(prefix, prefix + count);
    expected.insert(expected.end(), common, common + sizeof(common) / sizeof(*common));
    return movie.match(mode, &expected[0], expected.size(),
        requests == 1 && fixture_socket_policy(movie.context) ? result : FVM_ERROR);
}
