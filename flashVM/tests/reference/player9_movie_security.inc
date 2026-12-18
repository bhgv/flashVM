/* Copyright (c) 2026 bhgv
 * EN: Exercise isolated SWF provenance and the native SharedObject store in both engines.
 * RU: Проверить происхождение SWF и хранение SharedObject в обоих движках.
 */

struct PeerMovie
{
    const Bytes &image;  /* Unmodified SWF used for either participant. */
    std::string source;  /* Absolute child origin supplied by the library provider. */
    unsigned int opened; /* Number of calls that resolved the child. */
};


/* EN: Supply the exact peer SWF identified by the requested relative path.
 * RU: Выдать точный SWF участника по запрошенному относительному пути. */
FVM_Result read_security_peer(const char *, const char *path, FVM_SWFLibrarySource *source, void *state)
{
    PeerMovie &peer = *static_cast<PeerMovie *>(state);
    if (std::strcmp(path, "peer.swf"))
    {
        return FVM_NOT_FOUND;
    }
    source->location = peer.source.c_str();
    source->bytes = &peer.image[0];
    source->size = peer.image.size();
    ++peer.opened;
    return FVM_OK;
}


/* EN: Verify script access from one independently assigned HTTP or HTTPS origin.
 * RU: Проверить доступ из независимо заданного профиля HTTP или HTTPS. */
bool script_grant(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const char *parent_base,
                  const char *grant, bool accepted)
{
    const std::string base = std::string(parent_base) + "/policy.swf";
    PeerMovie peer = {image, std::string("https://child.test/peer.swf?role=child&grant=") + grant, 0};
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, base.c_str());
    if (result == FVM_OK)
    {
        result = fvm_swf_set_library_reader(movie.context, base.c_str(), read_security_peer, &peer);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *const permission[] = {"child true false", "content true", "child index true", "application domain true",
        "relation before false true false", "relation after false true true"};
    const char *const rejection[] = {"child false false", "blocked 2121", "child index SecurityError",
        "application domain blocked 2119", "relation before false false false", "relation after false false true"};
    return movie.match(mode, accepted ? permission : rejection, 6,
                       peer.opened == 1 ? result : FVM_ERROR);
}


/* EN: Check image positions and identities, one VFS load and invalidation on text assignment.
 * RU: Проверить позиции и идентичность изображений, одну загрузку VFS и удаление ссылки при замене текста. */
bool markup_images(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    const char *base = "https://parent.test/policy.swf?role=html";
    PeerMovie peer = {image, "https://parent.test/peer.swf?role=inline", 0};
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, base);
    if (result == FVM_OK)
    {
        result = fvm_swf_set_library_reader(movie.context, base, read_security_peer, &peer);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *const traces[] = {"image positions [A B CD] 2", "condensed image [A  B]", "named image positions [   plain]",
        "embedded true true", "external true true", "missing null null",
        "inline first frame", "external completed true", "image removed null null"};
    return movie.match(mode, traces, sizeof(traces) / sizeof(*traces), result == FVM_OK && peer.opened != 1 ? FVM_ERROR : result);
}


typedef std::map<std::string, Bytes> PolicyRecords; /* Complete SOL records keyed by the native storage namespace. */


/* EN: Read or store complete SOL files from multiple independent contexts.
 * RU: Читать или сохранять полные SOL из нескольких независимых контекстов. */
FVM_Result settings_store(const FVM_AVM1SharedObjectRequest *request, void *host)
{
    PolicyRecords &records = *static_cast<PolicyRecords *>(host);
    const std::string key(request->key, request->key_size);
    if (request->operation == FVM_AVM1_SHARED_WRITE)
    {
        const unsigned char *data = static_cast<const unsigned char *>(request->bytes);
        records[key] = Bytes(data, data + request->size);
        return FVM_OK;
    }
    if (request->operation == FVM_AVM1_SHARED_READ)
    {
        const PolicyRecords::const_iterator prior = records.find(key);
        return prior == records.end() ? FVM_NOT_FOUND :
            request->receive(&prior->second[0], prior->second.size(), request->receive_userdata);
    }
    return FVM_UNSUPPORTED;
}


/* EN: Supply an exact word distinct from the debugger's built-in default.
 * RU: Выдать точное слово, отличное от значения встроенного профиля отладки. */
FVM_Result settings_capabilities(FVM_Context *, FVM_Player9Operation operation, size_t count,
                                 const FVM_Value *, FVM_Value *out, void *)
{
    if (operation != FVM_PLAYER9_CAPABILITIES_INTERNAL || count)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_value_number(out, 2147483684.0);
    return FVM_OK;
}


/* EN: Use a new movie and observe the persistent record selected by its own settings mode.
 * RU: Открыть новый фильм и проверить выбранную его режимом постоянную запись. */
bool settings_movie(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, PolicyRecords &store,
                    const char *host, bool legacy, bool write, bool found, bool host_capabilities = true)
{
    const std::string source = std::string("https://") + host + "/policy.swf?role=storage&legacy=" +
        (legacy ? "1" : "0") + (write ? "&write=7" : "");
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, source.c_str());
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_shared_object_storage(movie.context, settings_store, &store);
    }
    if (result == FVM_OK && host_capabilities)
    {
        result = fvm_player9_set_callback(movie.context, settings_capabilities, 0);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *const locked = legacy ? "settings locked false" : "settings locked true";
    const char *const traces[] = {host_capabilities ? "capabilities word 2147483684" : "capabilities word 0",
        "IME flash.system::IME true false", "IME event true", "IME handler removed true", "exact default true",
        legacy ? "exact chosen false" : "exact chosen true", found ? "stored 7" : "stored undefined",
        write ? "flush flushed" : locked, locked};
    return movie.match(mode, traces, write ? 9 : 8, result);
}


/* EN: Compare secure and downgraded access and preserve exact records on legacy migration.
 * RU: Сравнить защищённый доступ и переход с HTTPS на HTTP, сохранив точные записи при миграции. */
bool movie_security(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    PolicyRecords store;
    return script_grant(runtime, mode, image, "https://parent.test", "none", false) &&
        script_grant(runtime, mode, image, "https://parent.test", "normal", true) &&
        script_grant(runtime, mode, image, "http://parent.test", "normal", false) &&
        script_grant(runtime, mode, image, "http://parent.test", "insecure", true) &&
        settings_movie(runtime, mode, image, store, "store.example.co.uk", false, true, false, false) &&
        settings_movie(runtime, mode, image, store, "www.example.co.uk", false, false, false) &&
        settings_movie(runtime, mode, image, store, "store.example.co.uk", true, true, true) &&
        settings_movie(runtime, mode, image, store, "www.example.co.uk", true, false, true) &&
        settings_movie(runtime, mode, image, store, "www.example.co.uk", false, false, false);
}
