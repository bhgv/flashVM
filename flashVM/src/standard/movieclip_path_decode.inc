/* Copyright (c) 2026 bhgv
 * EN: Materialize retained path commands in their requested coordinate space.
 * RU: Сборка сохранённых команд контура в запрошенном пространстве координат.
 */


/* EN: Read plain numeric fields of native records directly. Other graphs retain the existing conversion.
 * RU: Читать числовые поля нативных записей напрямую. Для других графов сохранено обычное преобразование. */
FVM_Result path_coordinate(FVM_Context *context, FVM_Object *record, const char *name, bool native, double &out)
{
    if (!native)
    {
        return numeric(context, record, name, out);
    }
    FVM_Value value;
    if (field(record, name, value) != FVM_OK || value.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = value.number;
    return FVM_OK;
}


/* EN: Decode a retained command to owned scalars, preserving coordinate lookup order.
 * RU: Прочитать команду в собственные числа, сохранив порядок чтения координат. */
FVM_Result decode_path_command(FVM_Context *context, FVM_Object *record, bool native, FVM_PathCommand &command)
{
    unsigned long verb = 0;
    if (integer_field(record, "verb", FVM_PATH_CLOSE, verb) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *const x[] = {"x0", "x1", "x2"}, *const y[] = {"y0", "y1", "y2"};
    const unsigned count = verb == FVM_PATH_CUBIC ? 3 : verb == FVM_PATH_QUADRATIC ? 2 : 1;
    command.verb = static_cast<FVM_PathVerb>(verb);
    for (unsigned i = 0; i < count; ++i)
    {
        FVM_Result result = path_coordinate(context, record, x[i], native, command.x[i]);
        if (result == FVM_OK)
        {
            result = path_coordinate(context, record, y[i], native, command.y[i]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN: Build a path owned by the caller on success. A validated native table can
 * be traversed in order and transformed as it is copied. The owner holds the
 * private managed graph for the duration of this call.
 * RU: Собрать контур во владении вызывающего при успехе. Проверенную нативную
 * таблицу можно пройти последовательно и преобразовать при копировании.
 * Владелец удерживает внутренний граф на время вызова. */
FVM_Result path(FVM_Context *context, FVM_Object *part, const FVM_Affine &matrix, FVM_Path **out)
{
    FVM_Object *commands = 0;
    FVM_Result result = private_object(part, "commands", commands);
    if (result != FVM_OK || !commands)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    const fvm_movieclip_path::Hull *hull = fvm_movieclip_path::retained_hull(*commands);
    const bool native = hull && hull->valid && commands->owner == context;
    if (native && !fvm_path_affine_valid(&matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnedPath geometry(0);
    result = fvm_path_create(&geometry.path);
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: Reuse the local command stream for new transforms. Every consumer
     * receives an independent path. Misses still validate the managed records.
     * RU: Применять новую матрицу к готовым локальным командам. Потребитель
     * получает собственный контур. При промахе снова проверить записи VM. */
    OwnedPath local(0);
    if (native)
    {
        const FVM_Path *cached = fvm_movieclip_path::local_path(*commands);
        if (cached)
        {
            result = fvm_path_append(geometry.path, cached, &matrix);
            if (result == FVM_OK)
            {
                *out = geometry.path;
                geometry.path = 0;
            }
            return result;
        }
        (void)fvm_path_create(&local.path);
    }
    Slots::iterator next = commands->indexed.begin();
    for (unsigned long i = 0; i < commands->indexed.size(); ++i)
    {
        const Slots::iterator entry = native ? next : commands->indexed.find(i);
        if (entry == commands->indexed.end() || entry->first != i || entry->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_PathCommand command = {};
        result = decode_path_command(context, entry->second.object, native, command);
        if (result == FVM_OK && local.path && fvm_path_add(local.path, &command) != FVM_OK)
        {
            fvm_path_destroy(local.path);
            local.path = 0;
        }
        if (result != FVM_OK || (native && !fvm_path_transform_command(command, &matrix)))
        {
            return result != FVM_OK ? result : FVM_INVALID_ARGUMENT;
        }
        result = fvm_path_add(geometry.path, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (native)
        {
            ++next;
        }
    }
    if (local.path)
    {
        fvm_movieclip_path::keep_local_path(*commands, local.path);
    }
    if (!native)
    {
        result = fvm_path_transform(geometry.path, &matrix);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    *out = geometry.path;
    geometry.path = 0;
    return FVM_OK;
}
