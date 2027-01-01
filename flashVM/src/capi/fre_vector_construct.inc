/* Copyright (c) 2027 bhgv
 * [GC:] EN: Construct only those AVM2 vector specializations with an exact
 * FRE element representation. Never instantiate a class named by guest code.
 * RU: Создавать только векторы AVM2 с точным представлением элементов в FRE.
 * Не создавать пользовательские классы по имени.
 */


/* EN: Match short spellings and the canonical names used by AVM2 reflection.
 * Return AnyType as a miss, distinct from an actual Vector.<*> instance.
 * RU: Сопоставить сокращения и полные имена рефлексии AVM2. При отсутствии
 * вернуть AnyType, отличный от типа экземпляра Vector.<*>. */
static fvm_avm2::Type fre_vector_kind(const char *name)
{
    using namespace fvm_avm2;
    static const Type types[] = {
        VectorIntType, VectorUIntType, VectorNumberType, VectorAnyType, VectorObjectType,
        VectorSpatialType, VectorStringType, VectorBitmapDataType, VectorNestedIntType,
        VectorNestedUIntType, VectorNestedNumberType, VectorNestedAnyType,
        VectorNestedObjectType, VectorNestedSpatialType, VectorNestedStringType
    }; /* Exact cell types / Точные типы ячеек. */
    const char prefix[] = "__AS3__.vec::";
    if (std::strncmp(name,"Vector.<",sizeof("Vector.<")-1) && std::strncmp(name,prefix,sizeof(prefix)-1))
    {
        return AnyType;
    }
    static const struct
    {
        const char *name; /* Source spelling / Написание в исходнике. */
        Type type; /* AVM2 vector identity / Тип вектора AVM2. */
    } aliases[] = {
        {"Vector.<Vector3D>",VectorSpatialType},
        {"Vector.<flash.geom.Vector3D>",VectorSpatialType},
        {"Vector.<BitmapData>",VectorBitmapDataType},
        {"Vector.<flash.display.BitmapData>",VectorBitmapDataType},
        {"Vector.<Vector.<int>>",VectorNestedIntType},
        {"Vector.<Vector.<uint>>",VectorNestedUIntType},
        {"Vector.<Vector.<Number>>",VectorNestedNumberType},
        {"Vector.<Vector.<*>>",VectorNestedAnyType},
        {"Vector.<Vector.<Object>>",VectorNestedObjectType},
        {"Vector.<Vector.<Vector3D>>",VectorNestedSpatialType},
        {"Vector.<Vector.<flash.geom.Vector3D>>",VectorNestedSpatialType},
        {"Vector.<Vector.<String>>",VectorNestedStringType}
    };
    for (size_t i = 0; i < sizeof(aliases)/sizeof(*aliases); ++i)
    {
        if (!std::strcmp(name,aliases[i].name))
        {
            return aliases[i].type;
        }
    }
    for (size_t i = 0; i < sizeof(types)/sizeof(*types); ++i)
    {
        const char *qualified = vector_class_name(vector_class_for_type(types[i]));
        if (qualified && (!std::strcmp(name,qualified) ||
            (!std::strncmp(qualified,prefix,sizeof(prefix)-1) && !std::strcmp(name,qualified+sizeof(prefix)-1))))
        {
            return types[i];
        }
    }
    return AnyType;
}


/* [GC:] EN: Read optional exact length and fixed tokens from argv. Charge
 * the dense payload, root and token to frame before publishing out.
 * RU: Прочитать необязательные длину и fixed из argv. Проверить бюджет
 * плотных элементов, корня и токена в frame до публикации out. */
static FREResult construct_vector(Frame &frame, FVM_ExecutionWorkScope &work, fvm_avm2::Type type,
    uint32_t argc, FREObject *argv, FREObject *out)
{
    if (argc > 2)
    {
        return FRE_INVALID_ARGUMENT;
    }
    uint32_t length = 0;
    bool fixed = false;
    if (argc)
    {
        const FVM_Value *size = frame.find(argv[0]);
        if (!size)
        {
            return FRE_INVALID_OBJECT;
        }
        const FREResult checked = fvm_fre_collections::vector_length(*size,length);
        if (checked != FRE_OK)
        {
            return checked;
        }
    }
    if (argc == 2)
    {
        const FVM_Value *flag = frame.find(argv[1]);
        if (!flag || flag->metatable || flag->type != FVM_VALUE_BOOLEAN)
        {
            return flag ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        fixed = flag->boolean != 0;
    }
    const size_t reserved = 2U*sizeof(FVM_Value);
    if (frame.available < reserved || length > (frame.available-reserved)/sizeof(FVM_Value) ||
        length > fvm_avm2::byte_array_limit(frame.owner)/sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t payload = length*sizeof(FVM_Value);
    if (work.step() != FVM_OK || fvm_avm2::charge_byte_array(work,payload) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value value;
    const FVM_Result created = fvm_avm2::new_vector(frame.owner,type,length,fixed,value);
    if (created != FVM_OK)
    {
        return fvm_fre_collections::result(created);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    const FREResult stored = frame.store(value,out,true);
    if (stored == FRE_OK)
    {
        frame.available -= payload;
    }
    return stored;
}
