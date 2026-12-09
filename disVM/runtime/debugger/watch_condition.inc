/* Copyright (c) 2026 bhgv
 * EN: Copy a typed condition operand through the same guards as Watch.
 * RU: Скопировать типизированный операнд условия под той же защитой, что у Watch.
 */


/* [GC:] EN: Copy a named value from the active frame. Returns the SBL scalar
 * kind, 'p' plus the nil test for a reference, or zero when unavailable.
 * RU: Скопировать именованное значение из активного кадра. Вернуть тип SBL,
 * 'p' с признаком nil для ссылки или ноль, если значение недоступно. */
int dvm_debug_watch_operand(const DebugFrame *frame, int pc, const char *path, int64_t *integer, double *real)
{
    const SblMap *map = dvm_debug_module_symbols(frame->module->m);
    DebugCensus census = {0};
    if (!map || dvm_managed_ranges_begin(NULL, 0, NULL, 0, &census.access) != DVM_CELL_ACQUIRED)
    {
        return 0;
    }
    int kind = 0;
    WatchLocation where = {0};
    if (watch_location(&census, frame, map, pc, path, &where))
    {
        const SblType *layout = sblmap_resolve_type(map, where.type);
        size_t width = layout ? scalar_width(layout->kind) : 0;
        const uchar *cell = where.base + where.offset;
        WatchScalar value = {0};
        if (width && width <= where.room && where.offset % width == 0 &&
            scalar_slot(where.native, where.offset, width) && copy_scalar(&census, &value, cell, width))
        {
            kind = layout->kind;
            if (kind == 'f')
            {
                *real = value.real;
            }
            else if (kind == 'B')
            {
                *integer = value.big;
            }
            else if (kind == 'i')
            {
                *integer = (WORD)value.word;
            }
            else
            {
                *integer = value.byte;
            }
        }
        else if (layout && strchr("ARCLms", layout->kind) && where.room >= sizeof(void *) &&
                 where.offset % sizeof(void *) == 0 && pointer_slot(where.native, where.offset))
        {
            void *object = NULL;
            if (copy_scalar(&census, &object, cell, sizeof(object)))
            {
                kind = 'p';
                *integer = !object || object == H;
            }
        }
    }
    if (!dvm_range_access_end(&census.access))
    {
        abort();
    }
    return kind;
}
