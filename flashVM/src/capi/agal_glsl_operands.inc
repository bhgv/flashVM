/* Copyright (c) 2026 bhgv
 * EN: GLSL source addressing and shader register collection.
 * RU: Адресация источников GLSL и сбор регистров шейдера.
 */


/* EN: Format source bank/index and exact four-lane swizzle into bounded storage.
 * RU: Форматировать банк, номер и точный swizzle в ограниченную память. */
static void source_name(char *out, const AgalSource *source, unsigned int row,
    const AgalPlan *plan)
{
    static const char lanes[] = "xyzw"; /* AGAL component mapping / Компоненты. */
    unsigned int swizzle = source->swizzle;
    char name[GLSL_NAME_BYTES / 2U];
    if (source->indirect)
    {
        sprintf(name, "fvm_read_vc(%s%u.%c, %d)", prefix(source->index_type, plan->stage),
            (unsigned int)source->reg, lanes[source->index_lane], (int)source->offset + (int)row);
    }
    else if (source->type == AGAL_CONSTANT && plan->relative_constants)
    {
        sprintf(name, "fvm_vc[%u]", (unsigned int)source->reg + row);
    }
    else
    {
        sprintf(name, "%s%u", prefix(source->type, plan->stage), (unsigned int)source->reg + row);
    }
    sprintf(out, "%s.%c%c%c%c", name, lanes[swizzle & 3U],
        lanes[(swizzle >> 2) & 3U], lanes[(swizzle >> 4) & 3U], lanes[(swizzle >> 6) & 3U]);
}


/* EN: Track a validated source index. Matrix callers mark each used row.
 * RU: Учесть проверенный номер источника; матрица отмечает каждую читаемую строку. */
static void mark(ShaderRegisters *registers, const AgalSource *source, unsigned int row)
{
    if (source->indirect)
    {
        if (source->index_type == AGAL_ATTRIBUTE)
        {
            registers->attributes[source->reg] = 1;
        }
    }
    else if (source->type == AGAL_ATTRIBUTE)
    {
        registers->attributes[source->reg] = 1;
    }
    else if (source->type == AGAL_CONSTANT)
    {
        registers->constants[source->reg + row] = 1;
    }
}
