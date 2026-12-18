/* Copyright (c) 2026 bhgv
 * EN: Intern source annotation strings and serialize ABC metadata and trait indices.
 * RU: Сохранить строки аннотаций в пуле ABC и записать метаданные и индексы членов.
 */


/* EN: Require an annotation range to refer to initialized table entries.
 * RU: Проверить, что диапазон аннотаций относится к заполненным записям. */
static int metadata_range(FirAbcMetadataRange range, unsigned count)
{
    return range.first <= count && range.count <= count - range.first;
}


/* EN: Require a counted string inside the initialized source text buffer.
 * RU: Проверить, что строка заданной длины находится в заполненном буфере исходника. */
static int metadata_span(const FirAbcMetadata *table, unsigned offset, unsigned size)
{
    return offset <= table->used && size <= table->used - offset;
}


/* EN: Validate metadata references and add counted strings before writing the ABC pools.
 * RU: Проверить ссылки метаданных и добавить строки заданной длины до записи пулов ABC. */
static int prepare_metadata(FirAbcProgram *program, const FirAbcSourceUnit *unit)
{
    if (!unit)
    {
        return 1;
    }
    const FirAbcMetadata *table = &unit->metadata;
    if (table->count > FIR_ABC_METADATA_ENTRIES || table->value_count > FIR_ABC_METADATA_VALUES ||
        table->used > FIR_ABC_METADATA_TEXT || !metadata_range(table->exported, table->count))
    {
        return 0;
    }
    for (size_t i = 0; program->document && i < program->document->count; ++i)
    {
        if (!metadata_range(program->document->members[i].metadata, table->count))
        {
            return 0;
        }
    }
    for (unsigned i = 0; i < table->count; ++i)
    {
        const FirAbcMetadataEntry *entry = &table->entries[i];
        if (!entry->name_size || !metadata_span(table, entry->name, entry->name_size) ||
            entry->first > table->value_count || entry->count > table->value_count - entry->first)
        {
            return 0;
        }
        program->metadata_names[i] = string_bytes(program, table->text + entry->name, entry->name_size);
    }
    for (unsigned i = 0; i < table->value_count; ++i)
    {
        const FirAbcMetadataValue *value = &table->values[i];
        if (!metadata_span(table, value->key, value->key_size) ||
            !metadata_span(table, value->value, value->value_size))
        {
            return 0;
        }
        program->metadata_keys[i] = string_bytes(program, table->text + value->key, value->key_size);
        program->metadata_values[i] = string_bytes(program, table->text + value->value, value->value_size);
    }
    program->metadata = table;
    return !program->strings.failed;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_write_metadata(FirAbcBuffer *file, const FirAbcProgram *program)
{
    const FirAbcMetadata *table = program->metadata;
    fir_abc_uint(file, table ? table->count : 0U);
    for (unsigned i = 0; table && i < table->count; ++i)
    {
        const FirAbcMetadataEntry *entry = &table->entries[i];
        fir_abc_uint(file, program->metadata_names[i]);
        fir_abc_uint(file, entry->count);
        for (unsigned j = 0; j < entry->count; ++j)
        {
            fir_abc_uint(file, program->metadata_keys[entry->first + j]);
        }
        for (unsigned j = 0; j < entry->count; ++j)
        {
            fir_abc_uint(file, program->metadata_values[entry->first + j]);
        }
    }
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_write_trait_metadata(FirAbcBuffer *file, FirAbcMetadataRange range)
{
    if (range.count)
    {
        fir_abc_uint(file, range.count);
        /* Flex lists the last annotation closest to the trait first. */
        for (unsigned i = range.count; i; --i)
        {
            fir_abc_uint(file, range.first + i - 1U);
        }
    }
}
