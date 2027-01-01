/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exchange clipped pixel rectangles with owner-local ByteArrays.
 * RU: Обмен прямоугольниками пикселей с локальными ByteArray владельца.
 */


/* [GC:] EN: Construct a detached big-endian buffer. Both the temporary
 * VM root and the result token must fit before allocating any pixel bytes.
 * RU: Создать независимый буфер big-endian. Проверить место для корня VM
 * и выходного токена до выделения массива пикселей. */
FREResult export_argb(Frame &frame, FVM_ExecutionWorkScope &work, const FVM_BitmapState &bitmap,
    const FVM_BitmapRegion &region, size_t size, FREObject *out)
{
    if (!out)
    {
        return FRE_OK;
    }
    if (frame.available < 2U*sizeof(FVM_Value) || size > frame.available-2U*sizeof(FVM_Value) ||
        size > fvm_avm2::byte_array_limit(frame.owner))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Value value;
    FVM_Result status = new_private_bytes(frame,work,value);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    fvm_avm2::ByteArray *bytes = fvm_avm2::byte_array(frame.owner,value);
    if (!bytes)
    {
        return FRE_ILLEGAL_STATE;
    }
    {
        fvm_avm2::ByteArrayWriteAccess access(*bytes);
        status = access.resize(frame.owner,work,size);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
        fvm_avm2::bitmap_export_argb(bitmap,region,access.data().begin(),false);
        bytes->position = size;
    }
    const FREResult stored = frame.store(value,out,true);
    if (stored == FRE_OK)
    {
        frame.available -= size;
    }
    return stored;
}


/* [GC:] EN: Unlike guest EOFError, the data-only FRE failure must leave
 * the cursor, destination and outputs untouched. Check every byte first.
 * RU: В отличие от гостевого EOFError, ошибка FRE сохраняет курсор,
 * приёмник и выходы. Сначала проверить наличие всех байтов. */
FREResult exchange_argb(Frame &frame, FVM_Object &target, bool write, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc != (write ? 2U : 1U))
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *rect = frame.find(argv[0]);
    const FVM_Value *input = write ? frame.find(argv[1]) : 0;
    if (!rect || (write && !input))
    {
        return FRE_INVALID_OBJECT;
    }
    FVM_BitmapRegion region;
    const FREResult fields = coordinates(frame,*rect,4,region.box);
    if (fields != FRE_OK)
    {
        return fields;
    }
    FVM_BitmapState &bitmap = *fvm_bitmap_pixels(&target);
    fvm_avm2::bitmap_pixel_bounds(region,bitmap);
    const size_t count = static_cast<size_t>(region.width)*region.height;
    const size_t size = count*sizeof(uint32_t);
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!write)
    {
        return export_argb(frame,work,bitmap,region,size,out);
    }
    fvm_avm2::ByteArray *bytes = fvm_avm2::byte_array(frame.owner,*input);
    if (!bytes)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (bytes->shared() || bytes->domain_subscribed() || bytes->read_end != static_cast<size_t>(-1))
    {
        return FRE_ILLEGAL_STATE;
    }
    if (count)
    {
        fvm_avm2::ByteArrayReadAccess access(*bytes);
        if (access.available() < size)
        {
            return FRE_ILLEGAL_STATE;
        }
        const FVM_Result charge = fvm_avm2::charge_byte_array(work,size);
        if (charge != FVM_OK)
        {
            return fvm_fre_collections::result(charge);
        }
        if (fvm_bitmap_publish_write(target) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        fvm_avm2::bitmap_import_argb(bitmap,region,access.data().begin()+bytes->position,count,bytes->little);
        bytes->position += size;
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}
