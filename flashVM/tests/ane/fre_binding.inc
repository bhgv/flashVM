/* Copyright (c) 2027 bhgv
 * [GC:] EN: Bind a generated ANE to trusted callbacks and revoke a live function.
 * RU: Связать собранный ANE с обработчиками хоста и отозвать живую функцию.
 */
unsigned starts = 0; /* Extension initializer calls / Число запусков. */
unsigned stops = 0; /* Extension finalizer calls / Число завершений. */


/* EN: Return an integer through the actual callback token path.
 * RU: Вернуть целое число через штатные токены обработчика. */
FREObject answer(FREContext, void *data, uint32_t argc, FREObject [])
{
    FREObject result = 0;
    return !argc && data == &starts && FRENewObjectFromInt32(42,&result) == FRE_OK ? result : 0;
}


/* EN: Publish a single known function only for the expected extension data.
 * RU: Выдать единственную известную функцию при верных данных расширения. */
void start_context(void *data, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const uint8_t name[] = "answer";
    static const FRENamedFunction entry = {name,&starts,answer};
    *count = 1;
    *table = data == &starts ? &entry : 0;
}


/* EN: Count entries, including any unexpected calls from a rejected ANE.
 * RU: Учесть все входы, в том числе при ошибочном вызове для отклонённого ANE. */
void start_extension(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    ++starts;
    *data = &starts;
    *init = start_context;
    *finish = 0;
}


/* EN: Count cleanup only for the data published by start_extension.
 * RU: Засчитать завершение только для данных start_extension. */
void stop_extension(void *data)
{
    if (data == &starts)
    {
        ++stops;
    }
}


/* [GC:] EN: Use a native image compiled for target. Exercise mismatches,
 * optional cleanup and a stale pinned function after disposal. The DSO is
 * treated as bytes. The two callable pointers come from this executable.
 * RU: Использовать собранный для target образ. Проверить несовпадения,
 * необязательное завершение и отзыв закреплённой функции. DSO читается как
 * байты. Адреса двух функций принадлежат исполняемому файлу теста. */
bool bound_extension(FVM_Context *owner, const Bytes &image, const char *target, bool cleanup)
{
    const std::string prefix = std::string("META-INF/ANE/")+target+"/";
    Bytes xml = descriptor(target,"demo.so");
    std::string named(xml.begin(), xml.end());
    named.insert(named.find("<platforms>"),
        "<name>Flight</name><description><text xml:lang='de'/>"
        "<text xml:lang='ru'>Полёт</text><text xml:lang='en'>Test</text></description>"
        "<copyright>bhgv</copyright>");
    xml.assign(named.begin(), named.end());
    if (cleanup)
    {
        std::string text(xml.begin(),xml.end());
        text.insert(text.find("</applicationDeployment>"),"<finalizer>stop</finalizer>");
        xml.assign(text.begin(),text.end());
    }
    Archive archive;
    CHECK(archive.add(path,xml,cleanup));
    CHECK(archive.add(prefix+"demo.so",image,!cleanup));
    CHECK(archive.add(prefix+"library.swf",movie(51),cleanup));
    Bytes bytes = archive.finish();
    FVM_FREBinding binding = {};
    binding.struct_size = sizeof(binding);
    binding.id = span(identity);
    binding.version = span("1");
    binding.platform = span(target);
    binding.library = span("demo.so");
    binding.initializer = span("init");
    binding.finalizer = span(cleanup ? "stop" : "");
    binding.image = &image[0];
    binding.image_size = image.size();
    binding.open = start_extension;
    binding.close = cleanup ? stop_extension : 0;
    FVM_FREExtension *sentinel = reinterpret_cast<FVM_FREExtension *>(&starts);
    FVM_FREExtension *extension = sentinel;
    const unsigned before = starts;
    const unsigned closed = stops;
    Bytes changed(image);
    changed.back() ^= 1;
    for (unsigned i = 0; i < 10; ++i)
    {
        FVM_FREBinding bad = binding;
        switch (i)
        {
        case 0:
            bad.id = span("org.flashvm.library.other");
            break;
        case 1:
            bad.version = span("1.0");
            break;
        case 2:
            bad.platform = span("default");
            break;
        case 3:
            bad.library = span("other.so");
            break;
        case 4:
            bad.initializer = span("Init");
            break;
        case 5:
            bad.finalizer = span("other");
            bad.close = stop_extension;
            break;
        case 6:
            bad.image = &changed[0];
            break;
        case 7:
            --bad.struct_size;
            break;
        case 8:
            bad.open = 0;
            break;
        default:
            bad.close = cleanup ? 0 : stop_extension;
            break;
        }
        const FVM_Result expected = i >= 7 ? FVM_INVALID_ARGUMENT : i == 2 ? FVM_UNSUPPORTED : FVM_NOT_FOUND;
        CHECK(fvm_fre_extension_open_ane(owner,&bytes[0],bytes.size(),&bad,&extension) == expected);
        CHECK(fvm_fre_extension_defer_ane(owner, &bytes[0], bytes.size(), &bad, 1, &extension) == expected);
        CHECK(extension == sentinel && starts == before && stops == closed);
    }
    Archive wrong;
    CHECK(wrong.add(path,xml,false));
    CHECK(wrong.add(prefix+"demo.so",image,false));
    CHECK(wrong.add(prefix+"library.swf",Bytes(8,0),true));
    const Bytes broken = wrong.finish();
    CHECK(fvm_fre_extension_open_ane(owner,&broken[0],broken.size(),&binding,&extension) != FVM_OK);
    CHECK(extension == sentinel && starts == before && stops == closed);
    CHECK(fvm_fre_extension_open_ane(owner,&bytes[0],bytes.size(),&binding,&extension) == FVM_OK);
    CHECK(starts == before+1 && extension != sentinel);
    FVM_FREExtension *delayed = 0;
    CHECK(fvm_fre_extension_defer_ane(owner, &bytes[0], bytes.size(), &binding, 1, &delayed) == FVM_OK);
    CHECK(starts == before+1);
    bytes.assign(bytes.size(),0);
    xml.assign(xml.size(),0);
    FVM_FREContext *ctx = 0;
    FVM_Object *fn = 0;
    FVM_Value result;
    CHECK(fvm_fre_context_create(extension,0,&ctx) == FVM_OK);
    CHECK(fvm_fre_context_function(ctx,"answer",6,&fn) == FVM_OK);
    CHECK(fvm_gc_pin(owner,fn) == FVM_OK);
    CHECK(fvm_function_invoke(owner,fn,0,0,0,&result) == FVM_OK);
    CHECK(result.type == FVM_VALUE_NUMBER && result.number == 42);
    FVM_Object *dispatch = 0;
    FVM_Value key;
    CHECK(fvm_fre_context_dispatcher(ctx,&dispatch) == FVM_OK);
    CHECK(fvm_value_string_bytes(&key,"answer",6) == FVM_OK);
    CHECK(fvm_function_invoke(owner,dispatch,0,1,&key,&result) == FVM_OK);
    CHECK(result.type == FVM_VALUE_NUMBER && result.number == 42);
    CHECK(fvm_fre_context_dispose(ctx) == FVM_OK);
    CHECK(fvm_function_invoke(owner,fn,0,0,0,&result) == FVM_NOT_FOUND);
    CHECK(fvm_gc_unpin(owner,fn) == FVM_OK);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK && stops == closed+(cleanup ? 1U : 0U));
    /* EN: The archive is gone. Load through the same gate as AIR, twice.
     * RU: Архив удалён. Дважды пройти тот же путь загрузки, что и AIR. */
    FVM_Value args[2];
    fvm_value_undefined(args+1);
    args[1].type = FVM_VALUE_NULL;
    CHECK(fvm_value_string(args, identity) == FVM_OK);
    FVM_Value info;
    CHECK(fvm_fre_air_info(owner, *args, info) == FVM_OK && info.type == FVM_VALUE_OBJECT);
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
    const FVM_Value *version = info.object->indexed.get(fvm_avm2::LibrarySecond);
    CHECK(version && version->type == FVM_VALUE_STRING && !std::strcmp(version->string, "1"));
    const FVM_Value *name = info.object->indexed.get(fvm_avm2::LibraryFourth);
    const FVM_Value *about = info.object->indexed.get(fvm_avm2::LibraryFifth);
    const FVM_Value *credit = info.object->indexed.get(fvm_avm2::LibrarySixth);
    CHECK(name && name->type == FVM_VALUE_STRING && !std::strcmp(name->string, "Flight"));
    CHECK(about && about->type == FVM_VALUE_STRING && !std::strcmp(about->string, "Полёт"));
    CHECK(credit && credit->type == FVM_VALUE_STRING && !std::strcmp(credit->string, "bhgv"));
    CHECK(fvm_fre_air_load(owner, args, result) == FVM_OK && result.boolean);
    CHECK(fvm_fre_air_load(owner, args, result) == FVM_OK && result.boolean);
    CHECK(starts == before+2);
    CHECK(fvm_fre_air_create(owner, args, result) == FVM_OK && result.type == FVM_VALUE_OBJECT);
    CHECK(fvm_fre_air_dispose(owner, result.object) == FVM_OK);
    CHECK(fvm_fre_extension_close(delayed) == FVM_OK && stops == closed+(cleanup ? 2U : 0U));
    return true;
}


/* EN: Run both descriptor variants on an isolated owner and release it.
 * RU: Выполнить оба варианта дескриптора в отдельной ВМ и освободить её. */
bool binding_cases(const Bytes &image, const char *target)
{
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    FVM_Context *owner = 0;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime,&owner) == FVM_OK);
    const bool ok = bound_extension(owner,image,target,false) && bound_extension(owner,image,target,true);
    fvm_context_destroy(owner);
    fvm_runtime_destroy(runtime);
    return ok;
}
