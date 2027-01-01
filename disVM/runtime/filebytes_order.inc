/* Copyright (c) 2027 bhgv
 * EN: Stable two-key ranking over private byte snapshots for directory pages.
 * RU: Стабильная сортировка по двум ключам в частном снимке страницы каталога.
 */


/* EN: All pointers refer to one native snapshot. Direction affects the primary
 * key only. Keep the original position as the final stable tie-breaker.
 * RU: Все указатели относятся к одному снимку. Направление меняет лишь первый
 * ключ. Последний критерий равных строк — их исходная позиция. */
typedef struct FileOrderKey
{
    const char *primary; /* Requested column / Выбранный столбец. */
    const char *secondary; /* Ascending tie key / Дополнительный ключ по возрастанию. */
    int group; /* Fixed group order / Неизменный порядок групп. */
    int reverse; /* Descending primary / Убывание основного ключа. */
    int index; /* Original row / Исходная строка. */
} FileOrderKey;


/* EN: Compare two private rows with no global sort state or callbacks.
 * RU: Сравнить две частные строки без общего состояния и вызовов ВМ. */
static int file_order_compare(const void *left, const void *right)
{
    const FileOrderKey *a = left;
    const FileOrderKey *b = right;
    if (a->group != b->group)
    {
        return a->group - b->group;
    }
    int result = a->reverse ? strcmp(b->primary, a->primary) : strcmp(a->primary, b->primary);
    if (!result)
    {
        result = strcmp(a->secondary, b->secondary);
    }
    return result ? result : a->index - b->index;
}


/* EN: Parse exactly count rows, sort and return original byte indices.
 * Reject embedded NUL or malformed separators before publishing anything.
 * RU: Разобрать ровно count строк и вернуть исходные байтовые индексы.
 * До публикации отклонить нули внутри строки и неверные разделители. */
static int file_order_rows(uchar *src, int size, int reverse, uchar *indices, int count)
{
    FileOrderKey rows[Filebytes_Rows];
    int at = 0;
    for (int i = 0; i < count; ++i)
    {
        if (at >= size)
        {
            return -1;
        }
        rows[i].index = i;
        rows[i].reverse = reverse;
        rows[i].group = src[at++];
        rows[i].primary = (const char *)(src + at);
        for (int field = 0; field < 2; ++field)
        {
            while (at < size && src[at] >= ' ')
            {
                ++at;
            }
            if (at >= size || src[at] != (field ? '\n' : '\t'))
            {
                return -1;
            }
            src[at++] = 0;
            if (!field)
            {
                rows[i].secondary = (const char *)(src + at);
            }
        }
    }
    if (at != size)
    {
        return -1;
    }
    qsort(rows, count, sizeof(*rows), file_order_compare);
    for (int i = 0; i < count; ++i)
    {
        indices[i] = (uchar)rows[i].index;
    }
    return count;
}


/* [GC:] EN: The frame roots both arrays. Release the input guard before
 * sorting. Publish once even on overlap. A refusal leaves dst intact.
 * RU: Кадр удерживает оба массива. Сортировать после освобождения входа.
 * Публиковать один раз даже при перекрытии. При отказе сохранить dst. */
void Filebytes_order(void *frame)
{
    F_Filebytes_order call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Filebytes_order, ret), sizeof(*call.ret));
    const int size = byte_count(call.src, Filebytes_KeyBytes);
    const int count = byte_count(call.dst, Filebytes_Rows);
    WORD result = -1;
    if (size == 0 && count == 0)
    {
        result = 0;
    }
    else if (count > 0 && size >= 3 * count)
    {
        uchar output[Filebytes_Rows];
        uchar *input = malloc((size_t)size);
        if (input)
        {
            if (!dvm_runtime_bytes_snapshot(call.src->data, input, size) &&
                file_order_rows(input, size, call.reverse, output, count) == count &&
                !dvm_runtime_bytes_publish(output, call.dst->data, count))
            {
                result = count;
            }
            free(input);
        }
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}
