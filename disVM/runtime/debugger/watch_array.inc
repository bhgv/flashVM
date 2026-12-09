/* Copyright (c) 2026 bhgv
 * EN: Resolve typed owning arrays and slices through one checked backing allocation.
 * RU: Разрешать типизированные массивы и срезы по проверенной области хранения.
 */


/* EN: Check a copied view against the backing storage before forming any element address.
 * RU: Проверить скопированный диапазон по области хранения до вычисления адресов элементов. */
static int array_range(const Array *view, uintptr_t storage, size_t capacity)
{
    size_t width = (size_t)view->t->size;
    uintptr_t begin = (uintptr_t)view->data;
    if (begin < storage || begin - storage > capacity)
    {
        return 0;
    }
    size_t offset = (size_t)(begin - storage);
    return offset % width == 0 && (size_t)view->len <= (capacity - offset) / width;
}


/* [GC:] EN: Read the header and check each logical element against its real backing extent.
 * The view guard also holds its strong root cell until the enclosing query ends.
 * RU: Прочитать заголовок и проверить элементы по реальной области хранения.
 * Защита среза удерживает его сильную ссылку на владельца до конца запроса. */
static int array_view(DebugCensus *census, Array *value, size_t extent, Array *copy)
{
    if (extent < sizeof(*copy) || !copy_scalar(census, copy, value, sizeof(*copy)))
    {
        return 0;
    }
    Type *native = copy->t;
    if (!native || native == H || native->size <= 0 || copy->len < 0)
    {
        census->flags |= 8;
        return 0;
    }
    Array *root = copy->root;
    if (root && root != H)
    {
        Heap *heap = D2H(root);
        size_t bytes = poolmsize(heapmem, heap);
        Array owner;
        if (bytes < sizeof(Heap) + sizeof(Array) || heap->t != &Tarray ||
            !copy_scalar(census, &owner, root, sizeof(owner)) ||
            (owner.root && owner.root != H) || owner.t != native)
        {
            census->flags |= 8;
            return 0;
        }
        extent = bytes - sizeof(Heap);
    }
    else
    {
        root = value;
    }
    if (!array_range(copy, (uintptr_t)root + sizeof(Array), extent - sizeof(Array)))
    {
        census->flags |= 8;
        return 0;
    }
    return 1;
}


/* [GC:] EN: Visit array elements within their checked stride and backing allocation.
 * RU: Обойти элементы массива в пределах проверенного шага и области хранения. */
static int typed_array(DebugCensus *census, Array *value, size_t extent, const SblType *element)
{
    Array copy;
    if (!array_view(census, value, extent, &copy))
    {
        return 0;
    }
    Type *native = copy.t;
    enum { ScalarPreview = 32, StructuredPreview = 8 }; /* Keep ordinary locals visible beside large arrays. */
    size_t limit = strchr("bifB", element->kind) ? ScalarPreview : StructuredPreview;
    size_t count = (size_t)copy.len;
    if (count > limit)
    {
        count = limit;
        census->flags |= 2;
    }
    for (size_t i = 0; i < count; ++i)
    {
        char label[24];
        snprintf(label, sizeof(label), "[%zu]", i);
        if (!project(census, native, copy.data + i * native->size, 0, native->size, label, element, 0))
        {
            return 0;
        }
    }
    return 1;
}
