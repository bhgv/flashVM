/* Copyright (c) 2026 bhgv
 * EN: Accumulate ordered annotations and arguments within one AS3 source unit.
 * RU: Собрать упорядоченные аннотации и аргументы одной единицы AS3.
 */


/* EN: Copy counted text to the table and return its validated offset.
 * RU: Скопировать строку заданной длины и вернуть её проверенное смещение. */
static unsigned metadata_text(FirAbcMetadata *table, const char *text, size_t size)
{
    const unsigned offset = table->used;
    memcpy(table->text + offset, text, size);
    table->used += (unsigned)size;
    return offset;
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
unsigned source_metadata_mark(void)
{
    return project ? project->metadata.count : 0;
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
void source_metadata_open(const char *name, SourceMark at)
{
    if (!project || source_failed())
    {
        return;
    }
    FirAbcMetadata *table = &project->metadata;
    const size_t size = strlen(name);
    if (!size || table->count == FIR_ABC_METADATA_ENTRIES || size > FIR_ABC_METADATA_TEXT - table->used)
    {
        reject(at, "AS3 metadata table limit exceeded");
        return;
    }
    const unsigned offset = metadata_text(table, name, size);
    table->entries[table->count++] = (FirAbcMetadataEntry){offset, (unsigned)size, table->value_count, 0};
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
void source_metadata_value(const char *key, const char *value, size_t size, SourceMark at)
{
    if (!project || source_failed())
    {
        return;
    }
    FirAbcMetadata *table = &project->metadata;
    const size_t key_size = strlen(key);
    const size_t remaining = FIR_ABC_METADATA_TEXT - table->used;
    if (!table->count || table->value_count == FIR_ABC_METADATA_VALUES || key_size > remaining ||
        size > remaining - key_size)
    {
        reject(at, "AS3 metadata argument limit exceeded");
        return;
    }
    const unsigned key_offset = metadata_text(table, key, key_size);
    const unsigned value_offset = metadata_text(table, value, size);
    table->values[table->value_count++] = (FirAbcMetadataValue){key_offset, (unsigned)key_size,
                                                              value_offset, (unsigned)size};
    ++table->entries[table->count - 1].count;
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
FirAbcMetadataRange source_metadata_since(unsigned mark)
{
    const unsigned count = source_metadata_mark();
    return (FirAbcMetadataRange){mark, count - mark};
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
void source_metadata_export(unsigned mark)
{
    if (project)
    {
        project->metadata.exported = source_metadata_since(mark);
    }
}


/* EN/RU: See source_metadata.h. / См. source_metadata.h. */
void source_metadata_discard(FirAbcMetadataRange range)
{
    if (project && range.count && range.first + range.count == project->metadata.count)
    {
        FirAbcMetadata *table = &project->metadata;
        const FirAbcMetadataEntry *first = &table->entries[range.first];
        table->value_count = first->first;
        table->used = first->name;
        table->count = range.first;
    }
}
