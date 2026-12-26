/* Copyright (c) 2026 bhgv
 * EN: Bind typed Matrix3D values to AVM2 property, constructor and call handlers.
 * RU: Связать Matrix3D с обработчиками свойств, конструкторов и вызовов AVM2.
 */
#ifndef FVM_AVM2_MATRIX3D_HPP
#define FVM_AVM2_MATRIX3D_HPP
#include "names.hpp"
#include "matrix3d_components.hpp"

namespace fvm_avm2
{
class Activation; /* EN: Supplies script conversions and the current work budget. / RU: Предоставляет преобразования скрипта и текущий бюджет работы. */


/* EN: Borrow the local typed matrix of value, or return null.
 * RU: Заимствовать локальную типизированную матрицу value либо вернуть ноль. */
Matrix3DData *matrix3d_value(FVM_Context *context, const FVM_Value &value);


/* EN: Borrow the payload of a Matrix3D receiver already validated in its VM.
 * RU: Заимствовать данные получателя Matrix3D, уже проверенного в своей VM. */
const Matrix3DData &matrix3d_payload(const FVM_Object &receiver);


/* EN: Borrow scalar-authoring state after validating the matrix receiver.
 * RU: Заимствовать состояние скалярных свойств проверенной матрицы. */
SpatialBasisState &matrix3d_spatial_basis(FVM_Object &receiver);


/* [GC:] EN: Commit staged coefficients into an already validated receiver.
 * Attached matrices synchronize their clip through the C ABI, errors preserve
 * state; detached matrices need no display transaction. No user callbacks.
 * RU: Опубликовать подготовленные коэффициенты проверенного receiver.
 * Привязанные матрицы синхронизируют клип через C ABI, при ошибке состояние
 * прежнее; отдельные матрицы не требуют транзакции сцены. Нет callback скрипта. */
FVM_Result matrix3d_publish(FVM_Object &receiver, const Matrix3DData &candidate);


/* [GC:] EN: Publish a new context-owned matrix initialized from data.
 * RU: Создать принадлежащую контексту матрицу из копии data. */
FVM_Result new_matrix3d_value(FVM_Context *context, const Matrix3DData &data, FVM_Value &out);


/* EN: Test whether key denotes a public member without allocating its value.
 * RU: Проверить наличие открытого члена key без создания его значения. */
bool matrix3d_member(const FVM_Value &key);


/* EN: Return the class or instance method arity, or NO_METHOD.
 * RU: Вернуть арность метода класса либо экземпляра или NO_METHOD. */
size_t matrix3d_arity(const FVM_Value &key, bool is_static = false);


/* EN: Interpolate translation and normalized raw rotation from source to target.
 * Keep out unchanged on invalid orientation. All three matrices may alias.
 * RU: Интерполировать перенос и нормализованный исходный поворот от source к target.
 * При неверной ориентации сохранить out. Допустимо совпадение всех трёх матриц. */
bool matrix3d_interpolate(const Matrix3DData &source, const Matrix3DData &target,
                          double percent, Matrix3DData &out);


/* EN: Convert typed arguments before committing changes to matrix or output vectors.
 * RU: Преобразовывать типизированные аргументы до изменения матрицы или выходных векторов. */
class Matrix3DOperation
{
    Activation &frame_; /* EN: Live AVM2 frame owning receiver and arguments. / RU: Активный кадр AVM2 с receiver и аргументами. */


    /* [GC:] EN: Convert between a matrix and the three Vector3D components in the chosen style.
     * RU: Перевести матрицу в три компонента Vector3D выбранного вида либо выполнить обратную операцию. */
    FVM_Result components(FVM_Object &receiver, bool recompose, size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Transform complete coordinate triples into a growable or fixed target.
     * RU: Преобразовать полные тройки координат в изменяемый либо фиксированный вектор. */
    FVM_Result vertices(const Matrix3DData &matrix, const FVM_Value *args);


    /* EN: Apply a translation, scale or rotation after converting numeric inputs.
     * RU: Выполнить перенос, масштабирование или поворот после приведения числовых аргументов. */
    FVM_Result modify(FVM_Object &receiver, const FVM_Value &key, size_t count, const FVM_Value *args);

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit Matrix3DOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Create an identity matrix or copy the supplied Vector of Numbers.
     * RU: Создать единичную матрицу либо скопировать заданный Vector чисел. */
    FVM_Result construct(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read a determinant, copied translation or independent raw coefficient vector.
     * RU: Прочитать определитель, копию позиции либо независимый вектор коэффициентов. */
    FVM_Result read(const Matrix3DData &matrix, const FVM_Value &key, FVM_Value &out);


    /* EN: Replace a typed position or the complete numeric payload.
     * RU: Заменить типизированную позицию или весь набор числовых данных. */
    FVM_Result write(FVM_Object &receiver, const FVM_Value &key, const FVM_Value &value);


    /* [GC:] EN: For null receiver return a new interpolated matrix, otherwise update the receiver.
     * Validate count rooted args and propagate conversion errors before mutation.
     * RU: При нулевом receiver вернуть новую интерполированную матрицу, иначе изменить receiver.
     * До записи проверить count удерживаемых args и передать ошибки приведения. */
    FVM_Result interpolate(FVM_Object *receiver, size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Invoke a transformation on the given matrix, writing the AS3 result to out.
     * RU: Выполнить преобразование матрицы и записать результат AS3 в out. */
    FVM_Result method(FVM_Object &receiver, const FVM_Value &key, size_t count,
                      const FVM_Value *args, FVM_Value &out);
};
}
#endif
