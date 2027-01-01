/* Copyright (c) 2027 bhgv
 * EN: Expose the AVM2 bitmap difference operation to native extensions.
 * RU: Открыть нативным расширениям операцию сравнения изображений AVM2.
 */


/* [GC:] EN: Borrow both operands from the current callback. Only a difference
 * image needs a pixel allocation and an extra root. Never invoke guest code.
 * RU: Заимствовать оба аргумента из текущего вызова. Пиксели и новый корень
 * нужны лишь для изображения разницы. Не вызывать код гостя. */
FREResult compare_image(Frame &frame, const FVM_BitmapState &left, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc != 1)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *argument = frame.find(argv[0]);
    if (!argument)
    {
        return FRE_INVALID_OBJECT;
    }
    if (!bitmap_argument(frame.owner, *argument))
    {
        return FRE_TYPE_MISMATCH;
    }
    const FVM_BitmapState *right = live(*argument);
    if (!right)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!out)
    {
        return FRE_OK;
    }
    const size_t reserved = 2U * sizeof(FVM_Value);
    const size_t limit = frame.available > reserved ? frame.available - reserved : 0;
    FVM_ExecutionWorkScope work(frame.owner);
    fvm_detail::vector<unsigned char> pixels;
    int code;
    FVM_Result status = fvm_avm2::bitmap_difference(work, left, *right, limit, code, pixels);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_Value value;
    if (pixels.empty())
    {
        fvm_value_number(&value, code);
        return frame.store(value, out);
    }
    const size_t bytes = pixels.size();
    status = fvm_bitmap_take_rgba(frame.owner, left.width, left.height, pixels, &value);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, value.object);
    const FREResult stored = frame.store(value, out, true);
    if (stored == FRE_OK)
    {
        frame.available -= bytes;
    }
    return stored;
}
