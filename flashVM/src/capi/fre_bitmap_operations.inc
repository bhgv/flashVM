/* Copyright (c) 2027 bhgv
 * [GC:] EN: Budgeted local operations on verified native BitmapData.
 * RU: Локальные операции с проверенным BitmapData в пределах бюджета.
 */


/* EN: Deduct the storage of a single native vector from the unpublished
 * clone budget. Divide before multiplying so 32-bit hosts reject overflow.
 * RU: Вычесть объём одного массива из локального бюджета копии.
 * Деление до умножения исключает переполнение на 32-битных хостах. */
template <class T>
bool charge_vector(const fvm_detail::vector<T> &values, size_t &remaining)
{
    if (values.size() > remaining / sizeof(T))
    {
        return false;
    }
    remaining -= values.size() * sizeof(T);
    return true;
}


/* [GC:] EN: Copy working pixels and retained geometry, leaving the frozen
 * display picture and recording with the source. Store the new root and
 * its token together, without calling a script constructor or getter.
 * RU: Скопировать рабочие пиксели и геометрию, оставить снимок для показа
 * и запись у источника. Вместе опубликовать корень и токен без обращения
 * к конструктору или геттеру гостя. */
FREResult clone_bitmap(Frame &frame, FVM_ExecutionWorkScope &work, const FVM_BitmapState &source, FREObject *out)
{
    if (!out)
    {
        return FRE_OK;
    }
    size_t remaining = frame.available;
    if (!charge_vector(source.pixels, remaining) || !charge_vector(source.preview_vertices, remaining) ||
        !charge_vector(source.preview_corner_points, remaining) || !charge_vector(source.preview_first_corners, remaining) ||
        !charge_vector(source.skin.points, remaining) || !charge_vector(source.skin.faces, remaining) ||
        !charge_vector(source.skin.batches, remaining) || !charge_vector(source.skin.palette, remaining) ||
        !charge_vector(source.skin.boxes, remaining) || !charge_vector(source.preview_projection, remaining) || remaining < 2U * sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t bytes = frame.available - remaining;
    FVM_Result status = fvm_avm2::charge_byte_array(work, bytes);
    FVM_Value result;
    if (status == FVM_OK)
    {
        status = fvm_bitmap_create_solid(frame.owner, source.width, source.height, source.transparent, 0, &result);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, result.object);
    FVM_BitmapState *copy = fvm_bitmap_pixels(result.object);
    if (!copy || copy->pixels.size() != source.pixels.size())
    {
        return FRE_ILLEGAL_STATE;
    }
    std::memcpy(copy->pixels.begin(), source.pixels.begin(), source.pixels.size());
    copy->preview_vertices = source.preview_vertices;
    copy->preview_corner_points = source.preview_corner_points;
    copy->preview_first_corners = source.preview_first_corners;
    copy->preview_projection.resize(source.preview_projection.size());
    copy->preview_revision = source.preview_revision;
    copy->skin = source.skin;
    const FREResult stored = frame.store(result, out, true);
    if (stored == FRE_OK)
    {
        frame.available -= bytes;
    }
    return stored;
}


/* EN: Preflight the temporary RGBA snapshot, the optional flood mark bits
 * and both span-stack allocations during growth. The native callback frees
 * these on return. Charge traversal work before requesting a stage update.
 * RU: Проверить временный снимок RGBA, биты посещения и два массива стека
 * при его расширении. Функция освобождает их до возврата. Учесть обход
 * до запроса обновления сцены. */
FREResult bitmap_scratch(Frame &frame, FVM_ExecutionWorkScope &work, const FVM_BitmapState &bitmap, bool flood)
{
    const size_t pixels = bitmap.pixels.size() / 4U;
    const size_t bytes = bitmap.pixels.size() + (flood ? (pixels + 7U) / 8U + pixels * 2U * sizeof(size_t) : 0U);
    if (bytes > frame.available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    return fvm_fre_collections::result(fvm_avm2::charge_byte_array(work, bytes));
}


/* [GC:] EN: Read the working RGBA image with the same masked ARGB test
 * as ActionScript. Only construct a Rectangle for a requested result.
 * RU: Проверить рабочие пиксели RGBA по той же маске ARGB, что в
 * ActionScript. Создать Rectangle только при запросе результата. */
FREResult color_bounds(Frame &frame, const FVM_BitmapState &bitmap, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc != 2 && argc != 3)
    {
        return FRE_INVALID_ARGUMENT;
    }
    uint32_t words[2];
    bool find = true;
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *arg = frame.find(argv[i]);
        if (!arg)
        {
            return FRE_INVALID_OBJECT;
        }
        if (i < 2)
        {
            if (!fvm_avm2::exact_byte_integer(*arg,false,words[i]))
            {
                return FRE_TYPE_MISMATCH;
            }
        }
        else if (arg->type == FVM_VALUE_BOOLEAN)
        {
            find = arg->boolean != 0;
        }
        else
        {
            return FRE_TYPE_MISMATCH;
        }
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!out)
    {
        return FRE_OK;
    }
    const FVM_Result scan = fvm_avm2::charge_byte_array(work,bitmap.pixels.size());
    if (scan != FVM_OK)
    {
        return fvm_fre_collections::result(scan);
    }
    FVM_Value values[4];
    fvm_bitmap_scan_bounds(&bitmap,words[0],words[1],find,values);
    return store_geometry(frame,work,true,values,out);
}
