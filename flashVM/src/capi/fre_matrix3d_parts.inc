/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exchange a rooted Vector.<Vector3D> with the AVM2 orientation
 * routines. RU: Обмен закреплённым Vector.<Vector3D> с функциями ориентации AVM2.
 */


/* EN: Match one counted orientation string without script conversion.
 * RU: Сверить стиль поворота по строке с явной длиной без вызова скрипта. */
static bool orientation_name(const FVM_Value &value, const char *name)
{
    const size_t size = fvm_value_string_size(&value);
    return size == std::strlen(name) && !std::memcmp(value.string,name,size);
}


/* [GC:] EN: Keep the vector rooted during each allocation. The frame
 * consumes three vector elements, their private coordinates and the usual
 * token and root. RU: Удержать вектор при каждом выделении. В бюджет
 * входят три элемента с координатами, токен и корень. */
static FREResult export_parts(Frame &frame, FVM_ExecutionWorkScope &work,
    const fvm_avm2::Matrix3DComponents &parts, FREObject *out)
{
    if (!out)
    {
        return FRE_OK;
    }
    const size_t cells = FVM_MATRIX3D_PARTS*(SpatialCount+1U);
    if (frame.available < (cells+2U)*sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    if (work.step(cells) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value value;
    FVM_Result status = fvm_avm2::new_vector(frame.owner,fvm_avm2::VectorSpatialType,FVM_MATRIX3D_PARTS,false,value);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    VectorValue *target = fvm_avm2::vector_value(frame.owner,value);
    const Vector3DData *fields[] = {&parts.position,&parts.rotation,&parts.scale};
    for (size_t i = 0; i < FVM_MATRIX3D_PARTS; ++i)
    {
        FVM_Value part;
        status = fvm_avm2::new_vector3d_value(frame.owner,*fields[i],part);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
        target->elements.set(i,part);
    }
    const FREResult result = frame.store(value,out,true);
    if (result == FRE_OK)
    {
        frame.available -= cells*sizeof(FVM_Value);
    }
    return result;
}


/* [GC:] EN: Read an optional style and either return components of receiver
 * or stage a matrix from the first three typed elements. Publish the Boolean
 * only after a successful scene transaction. RU: Прочитать стиль, получить
 * компоненты receiver или собрать матрицу по первым трём заданным элементам.
 * Вернуть Boolean только после успешного обновления сцены. */
static FREResult matrix_parts(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Object &receiver,
    bool compose, uint32_t argc, FREObject *argv, FREObject *out)
{
    const unsigned required = compose ? 1U : 0U;
    if (argc < required || argc > required+1)
    {
        return FRE_INVALID_ARGUMENT;
    }
    fvm_avm2::OrientationStyle style = fvm_avm2::EulerAngles;
    if (argc > required)
    {
        const FVM_Value *key = frame.find(argv[required]);
        if (!key || key->type != FVM_VALUE_STRING || key->metatable)
        {
            return key ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        if (orientation_name(*key,"axisAngle"))
        {
            style = fvm_avm2::AxisAngle;
        }
        else if (orientation_name(*key,"quaternion"))
        {
            style = fvm_avm2::Quaternion;
        }
        else if (!orientation_name(*key,"eulerAngles"))
        {
            return FRE_INVALID_ARGUMENT;
        }
    }
    Matrix3DData data = fvm_avm2::matrix3d_payload(receiver);
    fvm_avm2::Matrix3DComponents parts;
    if (!compose)
    {
        fvm_avm2::matrix3d_decompose(data,style,parts);
        return export_parts(frame,work,parts,out);
    }
    const FVM_Value *value = frame.find(argv[0]);
    const VectorValue *source = value ? fvm_avm2::vector_value(frame.owner,*value) : 0;
    if (!source || value->metatable || source->type != fvm_avm2::VectorSpatialType)
    {
        return value ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
    }
    Vector3DData *fields[] = {&parts.position,&parts.rotation,&parts.scale};
    bool complete = source->elements.size() >= FVM_MATRIX3D_PARTS;
    for (size_t i = 0; complete && i < FVM_MATRIX3D_PARTS; ++i)
    {
        const FVM_Value &item = source->elements[i];
        if (item.type == FVM_VALUE_NULL)
        {
            complete = false;
        }
        else if (!fvm_avm2::vector3d_value(frame.owner,item) || !spatial_argument(frame.owner,item))
        {
            return FRE_TYPE_MISMATCH;
        }
        else
        {
            *fields[i] = fvm_avm2::vector3d_snapshot(*item.object);
        }
    }
    if (complete && !fvm_avm2::matrix3d_recompose(data,style,parts))
    {
        return FRE_INVALID_ARGUMENT;
    }
    FREObject token = 0;
    if (out)
    {
        FVM_Value success;
        fvm_value_boolean(&success,complete);
        const FREResult status = frame.store(success,&token);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    return commit_matrix(receiver,data,token,out);
}
