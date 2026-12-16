/* Copyright (c) 2026 bhgv
 * EN: Drive the paired debugger across natively compiled AS3 project sources.
 * RU: Управлять парным отладчиком на исходниках нативно собранного проекта AS3.
 */

/* EN: Encode one borrowed movie or source index for the preview entry.
 * RU: Закодировать ролик или индекс исходников для входа в просмотр. */
std::string hex_bytes(const Bytes &bytes)
{
    static const char digits[] = "0123456789abcdef"; /* Hex digits. */
    std::string hex;
    hex.reserve(bytes.size() * 2);
    for (size_t i = 0; i < bytes.size(); ++i)
    {
        hex += digits[bytes[i] >> 4];
        hex += digits[bytes[i] & 15];
    }
    return hex;
}


/* EN: Control the current stop, accepting only the matching snapshot token.
 * RU: Управлять остановкой с подтверждением токена текущего снимка. */
bool resume(FVM_Context *context, FVM_Object *guest, MovieCommand command)
{
    FVM_Value args[2], result;
    fvm_value_number(&args[0], command);
    return fvm_object_get(context, guest, "debugStop", &args[1]) == FVM_OK &&
        fvm_object_call(context, guest, "control", 2, args, &result) == FVM_OK && result.boolean;
}


/* EN: Select the source path exercised by a native project preview.
 * RU: Выбрать путь по исходникам проекта в окне предпросмотра. */
enum ProjectKind
{
    SourceProject,    /* Native project with authored sources. */
    SwcProject,       /* Native entry and Flex package function. */
    InheritedProject, /* Authored virtual method from another source. */
    StaticProject,    /* Class-qualified method in another source. */
    StaticInitializer, /* A source breakpoint before the class becomes available. */
    InstanceInitializer /* The derived field runs before the base constructor. */
};


/* EN: Stop at a source breakpoint and issue one source step into its call.
 * RU: Остановиться на точке исходника и выполнить один шаг внутрь вызова. */
bool project_step(FVM_Context *context, FVM_Object *guest, unsigned unit, unsigned line)
{
    FVM_Value args[3], result, status, token;
    fvm_value_undefined(&status);
    fvm_value_number(&args[0], unit);
    fvm_value_number(&args[1], line);
    fvm_value_number(&args[2], 1);
    if (fvm_object_call(context, guest, "point", 3, args, &result) != FVM_OK || !result.boolean ||
        !await(context, guest, "debugPointAck", 1))
    {
        std::fprintf(stderr, "preview did not acknowledge a breakpoint at unit %u line %u\n", unit, line);
        return false;
    }
    if (fvm_object_get(context, guest, "debugPointStatus", &status) != FVM_OK ||
        status.type != FVM_VALUE_NUMBER || status.number != FVM_OK)
    {
        std::fprintf(stderr, "preview could not set a breakpoint at unit %u line %u (status %.0f)\n",
                     unit, line, status.type == FVM_VALUE_NUMBER ? status.number : double(FVM_ERROR));
        return false;
    }
    return resume(context, guest, MovieContinue) && await(context, guest, "debugUnit", unit) &&
        await(context, guest, "debugLine", line) &&
        fvm_object_get(context, guest, "debugStop", &token) == FVM_OK && token.type == FVM_VALUE_NUMBER &&
        resume(context, guest, MovieSourceStep) && await(context, guest, "debugStop", token.number + 1);
}


/* EN: Follow a few source steps through a lazy Flex initializer to its static method.
 * RU: Пройти несколько исходных шагов через ленивый инициализатор Flex в статический метод. */
bool swc_static_points(FVM_Context *context, FVM_Object *guest)
{
    for (unsigned step = 0; step < 8; ++step)
    {
        FVM_Value line, snapshot, token;
        if (fvm_object_get(context, guest, "debugLine", &line) != FVM_OK ||
            fvm_object_get(context, guest, "debugText", &snapshot) != FVM_OK)
        {
            return false;
        }
        if (line.type == FVM_VALUE_NUMBER && line.number == 12 && snapshot.type == FVM_VALUE_STRING &&
            std::strstr(snapshot.string, "ForeignRate.as"))
        {
            return true;
        }
        if (fvm_object_get(context, guest, "debugStop", &token) != FVM_OK || token.type != FVM_VALUE_NUMBER ||
            !resume(context, guest, MovieSourceStep) || !await(context, guest, "debugStop", token.number + 1))
        {
            return false;
        }
    }
    return false;
}


/* EN: Step from the constructor into the optional instance method and through
 * the two library source units. Borrow the IDE guest handle throughout.
 * RU: Войти из конструктора в метод, если он задан, затем в два исходника
 * библиотек. Указатель гостя IDE заимствуется. */
bool project_points(FVM_Context *context, FVM_Object *guest, unsigned entry_line,
    unsigned member_line, ProjectKind kind)
{
    FVM_Value snapshot;
    const bool statics = kind == StaticProject || kind == StaticInitializer;
    const unsigned start_unit = kind == InheritedProject ? 3 : 1;
    if (!await(context, guest, "debugUnit", start_unit) || !await(context, guest, "debugLine", entry_line))
    {
        return false;
    }
    if (kind == InstanceInitializer)
    {
        return resume(context, guest, MovieSourceStep) &&
            await(context, guest, "debugLine", 160) && await(context, guest, "debugUnit", 1) &&
            fvm_object_get(context, guest, "debugText", &snapshot) == FVM_OK &&
            snapshot.type == FVM_VALUE_STRING && std::strstr(snapshot.string, "initializeFields");
    }
    if (statics)
    {
        const unsigned unit = kind == StaticInitializer ? 6 : 1;
        const unsigned line = kind == StaticInitializer ? 89 : 81;
        return project_step(context, guest, unit, line) &&
            await(context, guest, "debugUnit", 6) && await(context, guest, "debugLine", 36) &&
            fvm_object_get(context, guest, "debugText", &snapshot) == FVM_OK &&
            snapshot.type == FVM_VALUE_STRING && std::strstr(snapshot.string, "amplify");
    }
    if (member_line && (!resume(context, guest, MovieSourceStep) ||
        !await(context, guest, "debugUnit", 1) || !await(context, guest, "debugLine", member_line) ||
        fvm_object_get(context, guest, "debugText", &snapshot) != FVM_OK ||
        snapshot.type != FVM_VALUE_STRING || !std::strstr(snapshot.string, "offset")))
    {
        return false;
    }
    const unsigned call_line = kind == InheritedProject || kind == SwcProject ? 14 : 10;
    if (!project_step(context, guest, 2, call_line))
    {
        return false;
    }
    if (kind == SwcProject)
    {
        return swc_static_points(context, guest);
    }
    const unsigned target = kind == InheritedProject ? 4 : 3;
    return await(context, guest, "debugUnit", target) &&
        await(context, guest, "debugLine", kind == InheritedProject ? 14 : 8) &&
        fvm_object_get(context, guest, "debugText", &snapshot) == FVM_OK &&
        snapshot.type == FVM_VALUE_STRING &&
        std::strstr(snapshot.string, kind == InheritedProject ? "shop.quote" : "measures.unitPrice");
}


/* EN: Use the IDE's native guest entry with embedded source and a queued line point.
 * RU: Запустить штатного гостя IDE со встроенным исходником и точкой на строке. */
bool preview(FVM_Context *context, const Bytes &image, const Bytes *project = 0,
    unsigned entry_line = 0, unsigned member_line = 0, ProjectKind kind = SourceProject)
{
    FVM_Object *input = 0;
    if (fvm_object_create(context, &input) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope input_root(context, input);
    if (fvm_paired_debug_movie_install(context, input) != FVM_OK)
    {
        return false;
    }
    const std::string hex = hex_bytes(image);
    const std::string symbols = project ? hex_bytes(*project) : std::string();
    FVM_Value args[4], handle, result, status;
    fvm_value_string(&args[0], hex.c_str());
    fvm_value_number(&args[1], 24);
    fvm_value_string(&args[2], symbols.c_str());
    fvm_value_boolean(&args[3], 1);
    const FVM_Result opened = fvm_object_call(context, input, "openMovieDebug", 4, args, &handle);
    if (opened != FVM_OK ||
        handle.type != FVM_VALUE_OBJECT)
    {
        std::fprintf(stderr, "openMovieDebug failed with %d\n", opened);
        return false;
    }
    FVM_Object *guest = handle.object;
    FVM_ObjectRootScope guest_root(context, guest);
    if (project)
    {
        const bool passed = project_points(context, guest, entry_line, member_line, kind);
        return fvm_object_call(context, guest, "close", 0, 0, &result) == FVM_OK && passed;
    }
    fvm_value_number(&args[0], 1);
    fvm_value_number(&args[1], 4);
    fvm_value_number(&args[2], 1);
    fvm_value_string(&args[3], "false");
    bool passed = await(context, guest, "debugLine", 3) && await(context, guest, "debugUnit", 1) &&
        fvm_object_call(context, guest, "point", 4, args, &result) == FVM_OK && result.boolean &&
        await(context, guest, "debugPointAck", 1) &&
        fvm_object_get(context, guest, "debugPointStatus", &status) == FVM_OK && status.number == FVM_OK;
    fvm_value_number(&args[1], 5);
    fvm_value_string(&args[3], "true");
    passed = passed && fvm_object_call(context, guest, "point", 4, args, &result) == FVM_OK && result.boolean &&
        await(context, guest, "debugPointAck", 2) &&
        fvm_object_get(context, guest, "debugPointStatus", &status) == FVM_OK && status.number == FVM_OK &&
        resume(context, guest, MovieContinue) && await(context, guest, "debugLine", 5) &&
        await(context, guest, "debugUnit", 1);
    return fvm_object_call(context, guest, "close", 0, 0, &result) == FVM_OK && passed;
}


/* EN: Load the two borrowed paths for the compiled native project acceptance.
 * RU: Загрузить ролик и карту, собранные нативным проектом для проверки. */
bool project_preview(FVM_Runtime *runtime, const char *swf, const char *index,
    unsigned entry_line, unsigned member_line, ProjectKind kind)
{
    std::ifstream movie(swf, std::ios::binary), sources(index, std::ios::binary);
    const Bytes image((std::istreambuf_iterator<char>(movie)), std::istreambuf_iterator<char>());
    const Bytes symbols((std::istreambuf_iterator<char>(sources)), std::istreambuf_iterator<char>());
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = !image.empty() && !symbols.empty();
    for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        FVM_Context *context = 0;
        passed = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_execution_set_mode(context, modes[i], 0) == FVM_OK &&
            preview(context, image, &symbols, entry_line, member_line, kind);
        std::printf("Dis IDE linked ABC preview mode %d on %s, %s\n", modes[i], fvm_jit_backend_name(),
            passed ? "PASS" : "FAIL");
        fvm_context_destroy(context);
    }
    return passed;
}
