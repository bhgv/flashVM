/* Copyright (c) 2027 bhgv
 * [GC:] EN: Matrix operations on snapshots without AVM2 script dispatch.
 * RU: Операции над копиями матриц без вызова скриптов AVM2.
 */


/* [GC:] EN: Transform an admitted Point as a position or a direction.
 * RU: Преобразовать проверенный Point как положение или направление. */
FREResult matrix_point(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Affine matrix,
    const FVM_Value &point, bool delta, FREObject *out)
{
    if (fvm_fre::geometry_fields(frame.owner,point) != 2 || point.metatable)
    {
        return FRE_TYPE_MISMATCH;
    }
    double position[2];
    FREResult status = fvm_fre::coordinates(*point.object,2,0,position);
    if (status != FRE_OK)
    {
        return status;
    }
    if (delta)
    {
        matrix.x0 = 0;
        matrix.y0 = 0;
    }
    if (fvm_affine_transform_point(&matrix,position[0],position[1],position,position+1) != FVM_OK)
    {
        return FRE_INVALID_ARGUMENT;
    }
    return fvm_fre::finish_geometry(frame,work,*point.object,2,0,position,out);
}


/* EN: Match AVM2 diagonal and skewed inverse rules for finite results.
 * Reject unrepresentable determinants instead of publishing bogus zeros.
 * RU: Повторить правила AVM2 для конечных обратных матриц. При переполнении
 * определителя отклонить операцию до выдачи ложных нулей. */
bool matrix_inverse(FVM_Affine &m)
{
    if (m.xy == 0 && m.yx == 0)
    {
        if (m.xx == 0 || m.yy == 0)
        {
            return false;
        }
        m.xx = 1/m.xx;
        m.yy = 1/m.yy;
        m.x0 *= -m.xx;
        m.y0 *= -m.yy;
        return true;
    }
    const double determinant = m.xx*m.yy-m.xy*m.yx;
    if (determinant == 0)
    {
        const FVM_Affine identity = {1,0,0,1,0,0};
        m = identity;
        return true;
    }
    return determinant >= -DBL_MAX && determinant <= DBL_MAX && fvm_affine_invert(&m,&m) == FVM_OK;
}


/* [GC:] EN: Resolve one typed method and validate every argument. Only
 * commit a complete finite numeric result to previously verified slots.
 * RU: Разрешить типизированный метод и проверить аргументы. Записать
 * только полный конечный результат в заранее проверенные слоты. */
FREResult matrix_method(Frame &frame, FVM_Object &matrix, const char *name, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    FVM_Value key;
    fvm_value_string(&key,name);
    const size_t arity = fvm_avm2::matrix_arity(key);
    if (arity == FVM_AVM2_NO_METHOD || !std::strcmp(name,"toString") || !direct_method(matrix,name))
    {
        return FRE_NO_SUCH_NAME;
    }
    const bool numeric = !std::strcmp(name,"rotate") || !std::strcmp(name,"scale") ||
        !std::strcmp(name,"translate") || !std::strcmp(name,"identity");
    const bool box = !std::strcmp(name,"createBox") || !std::strcmp(name,"createGradientBox");
    if (argc > arity || argc < (box ? 2U : arity) || argc > 5)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const bool clone = !std::strcmp(name,"clone");
    const bool delta = !std::strcmp(name,"deltaTransformPoint");
    const bool point = delta || !std::strcmp(name,"transformPoint");
    const bool concat = !std::strcmp(name,"concat");
    FREResult status = fvm_fre::matrix_fields(matrix,clone || point ? 0U : (1U<<fvm_fre::MatrixSlots)-1U);
    if (status != FRE_OK)
    {
        return status;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step(fvm_fre::MatrixSlots) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Affine values = fvm_avm2::matrix_snapshot(matrix);
    if (clone)
    {
        return out ? fvm_fre::store_matrix(frame,work,values,out) : FRE_OK;
    }
    if (point || concat)
    {
        const FVM_Value *arg = frame.find(argv[0]);
        if (!arg)
        {
            return FRE_INVALID_OBJECT;
        }
        if (point)
        {
            return matrix_point(frame,work,values,*arg,delta,out);
        }
        if (!fvm_fre::matrix_argument(frame.owner,*arg))
        {
            return FRE_TYPE_MISMATCH;
        }
        status = fvm_fre::matrix_fields(*arg->object,0);
        if (status != FRE_OK)
        {
            return status;
        }
        values = fvm_avm2::matrix_concatenate(values,fvm_avm2::matrix_snapshot(*arg->object));
    }
    else if (!std::strcmp(name,"invert"))
    {
        if (!matrix_inverse(values))
        {
            return FRE_INVALID_ARGUMENT;
        }
    }
    else if (numeric || box)
    {
        double scalars[5] = {0};
        status = fvm_fre::matrix_numbers(frame,argc,argv,scalars);
        if (status != FRE_OK)
        {
            return status;
        }
        values = fvm_avm2::matrix_numeric(values,key,scalars);
    }
    else
    {
        return FRE_NO_SUCH_NAME;
    }
    const double numbers[] = {values.xx,values.yx,values.xy,values.yy,values.x0,values.y0};
    FVM_Value updated[fvm_fre::MatrixSlots];
    for (unsigned i = 0; i < fvm_fre::MatrixSlots; ++i)
    {
        fvm_value_number(updated+i,numbers[i]);
        if (!fvm_fre::coordinate_value(updated[i]))
        {
            return FRE_INVALID_ARGUMENT;
        }
    }
    for (unsigned i = 0; i < fvm_fre::MatrixSlots; ++i)
    {
        matrix.indexed.set(i,updated[i]);
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}
