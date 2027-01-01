/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exchange column-major AVM2 transforms with FRE on the owner
 * thread. Validate arguments and reserve result tokens before scene writes.
 * RU: Обмен матрицами AVM2 по столбцам с FRE в потоке владельца.
 * Проверять аргументы и резервировать токены до изменения сцены.
 */
using fvm_avm2::Matrix3DData;
using fvm_avm2::VectorValue;


/* [GC:] EN: Borrow the exact numeric specialization from a live token.
 * RU: Заимствовать точную числовую специализацию по действующему токену. */
static VectorValue *matrix_numbers_vector(Frame &frame, const FVM_Value &value)
{
    VectorValue *numbers = fvm_avm2::vector_value(frame.owner,value);
    return numbers && !value.metatable && numbers->type == fvm_avm2::VectorNumberType ? numbers : 0;
}


/* EN: Copy a complete rawData token into staged coefficients. Match the VM
 * no-op for null and other lengths. RU: Скопировать полный rawData в черновик.
 * Как в ВМ, не менять коэффициенты при null и другой длине. */
static FREResult import_raw(Frame &frame, FREObject token, Matrix3DData &data)
{
    const FVM_Value *value = frame.find(token);
    if (!value)
    {
        return FRE_INVALID_OBJECT;
    }
    if (value->type == FVM_VALUE_NULL)
    {
        return FRE_OK;
    }
    const VectorValue *numbers = matrix_numbers_vector(frame,*value);
    if (!numbers)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (numbers->elements.size() == FVM_MATRIX3D_ELEMENTS)
    {
        for (size_t i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
        {
            data.values[i] = fvm_scene_detail::coefficient(numbers->elements[i].number);
        }
    }
    return FRE_OK;
}


/* [GC:] EN: Return an independent matrix or numeric vector in out. Charge
 * work, 16 logical elements, a token and a root to the current frame.
 * RU: Вернуть в out независимую матрицу либо вектор чисел. Учесть работу,
 * 16 логических элементов, токен и корень в текущем кадре. */
static FREResult export_matrix(Frame &frame, FVM_ExecutionWorkScope &work, const Matrix3DData &data,
    bool raw, FREObject *out)
{
    if (!out)
    {
        return FRE_OK;
    }
    if (frame.available < (FVM_MATRIX3D_ELEMENTS+2U)*sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    if (work.step(FVM_MATRIX3D_ELEMENTS) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value result;
    const FVM_Result status = raw ? fvm_avm2::new_vector(frame.owner,fvm_avm2::VectorNumberType,
        FVM_MATRIX3D_ELEMENTS,false,result) : fvm_avm2::new_matrix3d_value(frame.owner,data,result);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,result.object);
    if (raw)
    {
        VectorValue *copy = matrix_numbers_vector(frame,result);
        for (size_t i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
        {
            copy->elements.set_number(i,data.values[i]);
        }
    }
    const FREResult stored = frame.store(result,out,true);
    if (stored == FRE_OK)
    {
        frame.available -= FVM_MATRIX3D_ELEMENTS*sizeof(FVM_Value);
    }
    return stored;
}


/* [GC:] EN: Construct identity or copy the single argv vector in frame.
 * Return a rooted out under the current work budget.
 * RU: Создать единичную матрицу или копию единственного вектора argv.
 * Вернуть закреплённый out в frame с учётом бюджета work. */
static FREResult construct_matrix3d(Frame &frame, FVM_ExecutionWorkScope &work, uint32_t argc,
    FREObject *argv, FREObject *out)
{
    if (argc > 1)
    {
        return FRE_INVALID_ARGUMENT;
    }
    Matrix3DData data;
    const FREResult status = argc ? import_raw(frame,argv[0],data) : FRE_OK;
    return status == FRE_OK ? export_matrix(frame,work,data,false,out) : status;
}


/* EN: Commit staged values using the same display transaction as AVM2.
 * Set out only on success. A failed attached write preserves clip state.
 * RU: Записать матрицу через общую с AVM2 транзакцию сцены. Изменить out
 * только при успехе. Ошибка сохраняет состояние связанного клипа. */
static FREResult commit_matrix(FVM_Object &receiver, const Matrix3DData &data, FREObject token, FREObject *out)
{
    const Matrix3DData &prior = fvm_avm2::matrix3d_payload(receiver);
    if (std::memcmp(data.values,prior.values,sizeof(data.values)))
    {
        FVM_Scene3DMatrix matrix;
        std::memcpy(matrix.values,data.values,sizeof(matrix.values));
        const FVM_Result status = fvm_scene3d_matrix3d_set(receiver.owner,&receiver,&matrix);
        if (status != FVM_OK)
        {
            return status == FVM_INVALID_ARGUMENT ? FRE_INVALID_ARGUMENT : fvm_fre_collections::result(status);
        }
    }
    if (out)
    {
        *out = token;
    }
    return FRE_OK;
}


/* EN: Copy an exact Vector3D token into point without reading guest fields.
 * RU: Скопировать точный Vector3D в point без чтения полей гостевого кода. */
static FREResult matrix_point(Frame &frame, FREObject token, Vector3DData &point)
{
    const FVM_Value *input = frame.find(token);
    if (!input || !fvm_avm2::vector3d_value(frame.owner,*input) || !spatial_argument(frame.owner,*input))
    {
        return input ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
    }
    point = fvm_avm2::vector3d_snapshot(*input->object);
    return FRE_OK;
}


/* [GC:] EN: Transform complete xyz triples between two Vector.<Number>
 * tokens in argv. Reserve growth before writes, allowing in-place input.
 * RU: Преобразовать полные тройки xyz в двух Vector.<Number> из argv.
 * Расширить выход до начала записи. Вход и выход могут совпадать. */
static FREResult matrix_vertices(Frame &frame, FVM_ExecutionWorkScope &work, const Matrix3DData &data,
    FREObject *argv, FREObject *out)
{
    const FVM_Value *a = frame.find(argv[0]);
    const FVM_Value *b = frame.find(argv[1]);
    if (!a || !b)
    {
        return FRE_INVALID_OBJECT;
    }
    VectorValue *source = matrix_numbers_vector(frame,*a);
    VectorValue *target = matrix_numbers_vector(frame,*b);
    if (!source || !target)
    {
        return FRE_TYPE_MISMATCH;
    }
    const size_t size = source->elements.size();
    const size_t count = size - size%FVM_MATRIX3D_COMPONENTS;
    if (count > 0xffffffffU || work.step(count) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (target->elements.size() < count)
    {
        const FREResult resize = fvm_fre_collections::resize_vector(frame,*target,static_cast<uint32_t>(count),0);
        if (resize != FRE_OK)
        {
            return resize;
        }
    }
    for (size_t i = 0; i < count; i += FVM_MATRIX3D_COMPONENTS)
    {
        const Vector3DData p = {source->elements[i].number,source->elements[i+1].number,source->elements[i+2].number,0};
        const Vector3DData q = data.transform(p,false,true);
        target->elements.set_number(i,q.x);
        target->elements.set_number(i+1,q.y);
        target->elements.set_number(i+2,q.z);
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}


/* EN: Read or replace a property by verified name on receiver. A vector
 * returned to out is always a new object rooted in the active frame.
 * RU: Прочитать либо заменить свойство receiver по проверенному имени.
 * Вектор в out всегда является новым объектом с корнем в активном кадре. */
static FREResult matrix3d_property(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Object &receiver,
    const char *name, FREObject *input, FREObject *out)
{
    Matrix3DData data = fvm_avm2::matrix3d_payload(receiver);
    if (!std::strcmp(name,"determinant"))
    {
        if (input)
        {
            return FRE_READ_ONLY;
        }
        FVM_Value value;
        fvm_value_number(&value,data.determinant());
        return frame.store(value,out);
    }
    if (!std::strcmp(name,"position"))
    {
        if (!input)
        {
            return store_spatial(frame,work,data.position(),out);
        }
        Vector3DData xyz;
        const FREResult status = matrix_point(frame,*input,xyz);
        if (status != FRE_OK)
        {
            return status;
        }
        data.set_position(xyz);
        return commit_matrix(receiver,data,0,0);
    }
    if (!std::strcmp(name,"rawData"))
    {
        if (!input)
        {
            return export_matrix(frame,work,data,true,out);
        }
        const FREResult status = import_raw(frame,*input,data);
        return status == FRE_OK ? commit_matrix(receiver,data,0,0) : status;
    }
    return FRE_NO_SUCH_NAME;
}


/* EN: Stage composition or interpolation with the other matrix in argv.
 * Resolve both operands before a write so aliases use the original values.
 * RU: Подготовить композицию или интерполяцию с матрицей из argv.
 * Прочитать оба операнда до записи для совпадающих ссылок. */
static FREResult combine_matrix(Frame &frame, Matrix3DData &data, const char *name, FREObject *argv)
{
    const FVM_Value *other = frame.find(argv[0]);
    if (!other)
    {
        return FRE_INVALID_OBJECT;
    }
    const Matrix3DData *target = fvm_avm2::matrix3d_value(frame.owner,*other);
    if (!target || !spatial_argument(frame.owner,*other))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!std::strcmp(name,"interpolateTo"))
    {
        double fraction = 0;
        const FREResult status = matrix_numbers(frame,1,argv+1,&fraction);
        if (status != FRE_OK)
        {
            return status;
        }
        return fvm_avm2::matrix3d_interpolate(data,*target,fraction,data) ? FRE_OK : FRE_INVALID_ARGUMENT;
    }
    data.compose(*target,!std::strcmp(name,"prepend"));
    return FRE_OK;
}


/* EN: Stage a scale, translation or rotation. The axis and optional pivot
 * are Vector3D, the angle is in degrees. Reject zero scale before writing.
 * RU: Подготовить масштаб, перенос или вращение. Ось и необязательный центр
 * имеют тип Vector3D, угол задан в градусах. Отклонить нули масштаба до записи. */
static FREResult change_basis(Frame &frame, Matrix3DData &data, const char *name, uint32_t argc,
    FREObject *argv)
{
    const bool prepend = !std::strncmp(name,"prepend",sizeof("prepend")-1);
    const bool rotation = !std::strcmp(name,"appendRotation") || !std::strcmp(name,"prependRotation");
    double numbers[FVM_MATRIX3D_COMPONENTS] = {0};
    FREResult status = matrix_numbers(frame,rotation ? 1U : FVM_MATRIX3D_COMPONENTS,argv,numbers);
    if (status != FRE_OK)
    {
        return status;
    }
    if (rotation)
    {
        Vector3DData axis, pivot = {0,0,0,0};
        status = matrix_point(frame,argv[1],axis);
        if (status == FRE_OK && argc == 3 && argv[2])
        {
            status = matrix_point(frame,argv[2],pivot);
        }
        if (status == FRE_OK)
        {
            data.rotate(numbers[0],axis,pivot,prepend);
        }
        return status;
    }
    const Vector3DData xyz = {numbers[0],numbers[1],numbers[2],0};
    if (!std::strcmp(name,"appendScale") || !std::strcmp(name,"prependScale"))
    {
        if (!xyz.x || !xyz.y || !xyz.z)
        {
            return FRE_INVALID_ARGUMENT;
        }
        data.scale(xyz,prepend);
    }
    else
    {
        data.translate(xyz,prepend);
    }
    return FRE_OK;
}


#include "fre_matrix3d_parts.inc"


/* [GC:] EN: Dispatch a verified name on a typed receiver. Borrow argc
 * tokens from frame, preflight work and publish out only on success.
 * RU: Обработать проверенное имя для типизированного receiver. Заимствовать
 * argc токенов из frame, проверить work и записать out только при успехе. */
static FREResult matrix3d_member(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Object &receiver,
    const char *name, bool property, uint32_t argc, FREObject *argv, FREObject *out)
{
    if (property)
    {
        return matrix3d_property(frame,work,receiver,name,argv,out);
    }
    FVM_Value key;
    fvm_value_string(&key,name);
    const size_t arity = fvm_avm2::matrix3d_arity(key);
    if (!std::strcmp(name,"decompose") || !std::strcmp(name,"recompose"))
    {
        return matrix_parts(frame,work,receiver,!std::strcmp(name,"recompose"),argc,argv,out);
    }
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FRE_NO_SUCH_NAME;
    }
    const bool rotation = !std::strcmp(name,"appendRotation") || !std::strcmp(name,"prependRotation");
    if (argc != arity && !(rotation && argc == 2))
    {
        return FRE_INVALID_ARGUMENT;
    }
    Matrix3DData data = fvm_avm2::matrix3d_payload(receiver);
    FREObject token = 0;
    FREResult status = FRE_OK;
    if (!std::strcmp(name,"clone"))
    {
        return export_matrix(frame,work,data,false,out);
    }
    if (!std::strcmp(name,"transformVector") || !std::strcmp(name,"deltaTransformVector"))
    {
        Vector3DData point;
        status = matrix_point(frame,argv[0],point);
        return status == FRE_OK ? store_spatial(frame,work,
            data.transform(point,!std::strcmp(name,"deltaTransformVector")),out) : status;
    }
    if (!std::strcmp(name,"transformVectors"))
    {
        return matrix_vertices(frame,work,data,argv,out);
    }
    if (!std::strcmp(name,"identity"))
    {
        data = Matrix3DData();
    }
    else if (!std::strcmp(name,"transpose"))
    {
        data.transpose();
    }
    else if (!std::strcmp(name,"invert"))
    {
        FVM_Value result;
        fvm_value_boolean(&result,data.invert());
        if (out)
        {
            status = frame.store(result,&token);
        }
    }
    else if (!std::strcmp(name,"append") || !std::strcmp(name,"prepend") || !std::strcmp(name,"interpolateTo"))
    {
        status = combine_matrix(frame,data,name,argv);
    }
    else if (rotation || !std::strcmp(name,"appendScale") || !std::strcmp(name,"prependScale") ||
        !std::strcmp(name,"appendTranslation") || !std::strcmp(name,"prependTranslation"))
    {
        status = change_basis(frame,data,name,argc,argv);
    }
    else
    {
        return FRE_NO_SUCH_NAME;
    }
    return status == FRE_OK ? commit_matrix(receiver,data,token,out) : status;
}
