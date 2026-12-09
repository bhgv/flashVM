/* Copyright (c) 2026 bhgv
 * EN: Copy bounded Watch ranges without exposing heap references outside a query.
 * RU: Копировать ограниченные диапазоны Watch без передачи ссылок кучи за пределы запроса.
 */

enum { WatchPageElements = 8 }; /* Maximum leading indices in one explicit array response. */


/* [GC:] EN: Resolve the named array through guarded source locations, then check its native bounds.
 * RU: Разрешить именованный массив по защищённому пути и проверить его нативные границы. */
static const SblType *watch_page_array(DebugCensus *census, const DebugFrame *frame, int pc, const SblMap *map,
                                     const char *path, Array *copy)
{
    WatchLocation location = {0};
    if (!watch_location(census, frame, map, pc, path, &location))
    {
        return NULL;
    }
    const SblType *layout = sblmap_resolve_type(map, location.type);
    Type *native;
    void *array;
    size_t extent;
    if (!layout || layout->kind != 'A' || !edit_object(census, &location, &array, &native, &extent) ||
        native != &Tarray || !array_view(census, array, extent, copy))
    {
        return NULL;
    }
    return sblmap_resolve_type(map, layout->element);
}


/* [GC:] EN: Read a contiguous array segment and any reachable values that fit the response.
 * RU: Прочитать сплошной диапазон массива и доступные значения, помещающиеся в ответ. */
static size_t watch_page_values(DebugCensus *census, const Array *array, const SblType *element,
                               size_t start, int *exact)
{
    Watch *watch = census->client;
    size_t index = start;
    for (; index < (size_t)array->len && index - start < WatchPageElements; ++index)
    {
        char label[24];
        size_t used = watch->used;
        snprintf(label, sizeof(label), "[%zu]", index);
        if (!project(census, array->t, array->data + index * array->t->size, 0, array->t->size,
                     label, element, 0))
        {
            if (watch->used == used)
            {
                break;
            }
            ++index;
            break;
        }
        if (watch->used == used)
        {
            *exact = 0;
        }
    }
    typed_graph(census);
    return index;
}


/* EN/RU: See census.h. / См. census.h. */
void dvm_debug_watch_page(const DebugFrame *frame, int pc, unsigned long steps, const char *path,
                        size_t start, char *output, size_t capacity)
{
    static const char prefix[] = "{\"ok\":true,\"graph\":\""; /* JSON with a copied Watch subgraph. */
    const size_t trailer = 112; /* Reserve status, step key, next cursor, completeness and NUL. */
    if (capacity < sizeof(prefix) + trailer)
    {
        return;
    }
    DebugCensus census = {0};
    const SblMap *map = dvm_debug_module_symbols(frame->module->m);
    Watch watch = {.bytes = output + sizeof(prefix) - 1, .capacity = capacity - sizeof(prefix) - trailer,
        .symbols = map, .inline_id = CENSUS_NODES};
    census.edge = typed_edge;
    census.array = watcharray;
    census.client = &watch;
    DVM_CellResult guard = dvm_managed_ranges_begin(NULL, 0, NULL, 0, &census.access);
    if (guard != DVM_CELL_ACQUIRED)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"busy\"}\n");
        return;
    }
    Array copy;
    const SblType *element = pc >= 0 ? watch_page_array(&census, frame, pc, map, path, &copy) : NULL;
    int exact = 1;
    size_t end = start;
    if (element && start < (size_t)copy.len)
    {
        memcpy(output, prefix, sizeof(prefix));
        end = watch_page_values(&census, &copy, element, start, &exact);
    }
    if (!dvm_range_access_end(&census.access))
    {
        abort();
    }
    if (!element || end == start || (census.flags & (4 | 8)))
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"%s\"}\n",
            census.flags & 4 ? "busy" : "array range unavailable");
        return;
    }
    size_t next = end < (size_t)copy.len ? end : 0;
    snprintf(watch.bytes + watch.used, capacity - (size_t)(watch.bytes - output) - watch.used,
        "\",\"steps\":%lu,\"next\":%zu,\"exact\":%s}\n", steps, next, exact ? "true" : "false");
}
