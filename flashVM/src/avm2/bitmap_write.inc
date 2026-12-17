/* Copyright (c) 2026 bhgv
 * [GC:] EN: Write typed bitmap and geometry properties after AS3 conversion.
 * RU: Записывать типизированные свойства растра и геометрии после приведения AS3.
 */


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result BitmapOperation::write(FVM_Object &target, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = target.owner;
    if (display_matches(&target, BitmapType) && bitmap_display_property(name))
    {
        const Type field = core_name(name, "bitmapData") ? BitmapDataType : core_name(name, "pixelSnapping") ?
            StringType : BooleanType;
        FVM_Value converted = value;
        const FVM_Result result = frame_.coerce_operand(converted, field, FVM_AVM2_NO_CLASS);
        return result == FVM_OK ? write_bitmap_display(target, name, converted) : result;
    }
    const Type type = bitmap_value_type(context, object(&target));
    if (type == BitmapDataType)
    {
        return core_name(name, "width") || core_name(name, "height") || core_name(name, "transparent") ||
            core_name(name, "rect") ? raise_error(context, NativeReferenceError, "BitmapData property is read-only",
                FVM_AVM2_READ_ONLY_ERROR) : FVM_NOT_FOUND;
    }
    Type field;
    const char *key = type != AnyType ? property(type, name, field) : 0;
    if (!key)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "length"))
    {
        return raise_error(context, NativeReferenceError, "Asset property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value converted = value;
    const FVM_Result result = frame_.coerce_operand(converted, field, FVM_AVM2_NO_CLASS);
    if (result == FVM_OK && field == PointType && converted.type == FVM_VALUE_NULL)
    {
        return raise_error(context, NativeTypeError, "Rectangle point is null", FVM_AVM2_NULL_PROPERTY_ERROR);
    }
    return result == FVM_OK ? fvm_object_set(context, &target, key, &converted) : result;
}
