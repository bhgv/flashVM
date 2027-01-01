/* Copyright (c) 2026-2027 bhgv
 * EN: Verify selected classes against source and binary interfaces.
 * RU: Сверить выбранные классы с исходными и двоичными интерфейсами.
 */


/* EN: Check inherited and local public implementations against one interface.
 * RU: Сверить локальные и унаследованные открытые реализации с одним интерфейсом. */
static int check_members(Selection *selection, size_t index, const FirAbcImport *edge,
    const FirAbcClassSource *contract)
{
    const FirAbcClassSource *source = &selection->project->classes[index];
    for (size_t j = 0; j < contract->count; ++j)
    {
        const FirAbcClassMember *required = &contract->members[j];
        const FirAbcClassMember *provided = implementation(source, required);
        if (!fir_abc_member_callable(provided) ||
            fir_abc_member_variadic(provided) != fir_abc_member_variadic(required) ||
            provided->parameters != required->parameters ||
            !fir_abc_same_formals(provided->parameter_types, required->parameter_types, required->parameters) ||
            provided->defaults.count < required->defaults.count ||
            !fir_abc_same_type(&provided->type, &required->type))
        {
            char message[FIR_TEXT + 70];
            snprintf(message, sizeof(message), "incompatible AS3 interface method %s", required->name);
            return report(selection, index, edge, message);
        }
    }
    return 1;
}


/* EN: Visit each resolved binary contract once for the consumer being checked.
 * RU: Проверить каждый разрешённый контракт SWC один раз для данной единицы. */
static int check_binary(Selection *selection, size_t index, const FirAbcImport *edge,
    const DvmAbcContract *contract, const DvmAbcContract **visited, size_t *count)
{
    for (size_t i = 0; i < *count; ++i)
    {
        if (visited[i] == contract)
        {
            return 1;
        }
    }
    if (*count == DVM_ABC_BINARY_LIMIT)
    {
        return report(selection, index, edge, "excessive AS3 SWC interface graph");
    }
    visited[(*count)++] = contract;
    if (!check_members(selection, index, edge, contract->source))
    {
        return 0;
    }
    for (unsigned i = 0; i < contract->count; ++i)
    {
        if (!check_binary(selection, index, edge, contract->parents[i], visited, count))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Check obligations from source and binary graphs, reporting the initial implements edge.
 * RU: Проверить контракты исходников и SWC, указывая исходную связь implements. */
static int check_contracts(Selection *selection, size_t index)
{
    const DvmAbcSources *project = selection->project;
    const FirAbcSourceUnit *unit = &project->units[index];
    if (unit->base == FIR_ABC_INTERFACE)
    {
        return 1;
    }
    unsigned char checked[DVM_AS3_MAX_UNITS] = {0};
    const DvmAbcContract *visited[DVM_ABC_BINARY_LIMIT];
    size_t visited_count = 0;
    for (unsigned edge = 0; edge < unit->interface_count; ++edge)
    {
        const FirAbcImport *item = &unit->interfaces[edge];
        const size_t parent = selection->interfaces[index][edge];
        if (parent == NO_SOURCE)
        {
            if (!check_binary(selection, index, item, selection->binary[index][edge], visited, &visited_count))
            {
                return 0;
            }
            continue;
        }
        const unsigned char *closure = selection->contracts[parent];
        for (size_t i = 0; i < selection->count; ++i)
        {
            if (checked[i] || (i != parent && !closure[i]))
            {
                continue;
            }
            checked[i] = 1;
            if (!check_members(selection, index, item, &project->classes[i]))
            {
                return 0;
            }
            for (unsigned j = 0; j < project->units[i].interface_count; ++j)
            {
                const DvmAbcContract *binary = selection->binary[i][j];
                if (binary && !check_binary(selection, index, item, binary, visited, &visited_count))
                {
                    return 0;
                }
            }
        }
    }
    return 1;
}
