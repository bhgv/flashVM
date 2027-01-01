/* Copyright (c) 2026 bhgv
 * EN: Bind flash.geom.Vector3D values to the common AVM2 operation path.
 * RU: Связать значения flash.geom.Vector3D с общим путём исполнения AVM2.
 */
#ifndef FVM_AVM2_VECTOR3D_HPP
#define FVM_AVM2_VECTOR3D_HPP
#include "names.hpp"
#include "vector3d_math.hpp"

namespace fvm_avm2
{
class Activation; /* Coerces operands in the active script frame. */


/* EN: Return the local typed Vector3D receiver, or zero for any other value.
 * RU: Вернуть Vector3D своего контекста либо ноль для остальных значений. */
FVM_Object *vector3d_value(FVM_Context *context, const FVM_Value &value);


/* EN: Return an independent numeric copy of the four fields.
 * RU: Вернуть независимую числовую копию четырёх полей. */
Vector3DData vector3d_snapshot(const FVM_Object &vector);


/* [GC:] EN: Allocate a typed value initialized from copied coordinates.
 * RU: Создать типизированное значение из копии координат. */
FVM_Result new_vector3d_value(FVM_Context *context, const Vector3DData &data, FVM_Value &out);


/* EN: Read coordinates and derived lengths by counted public name.
 * RU: Прочитать координаты и длины по открытому имени с известным размером. */
FVM_Result read_vector3d(const FVM_Object &vector, const FVM_Value &key, FVM_Value &out);


/* [GC:] EN: Read a shared basis vector retained by the class token.
 * RU: Прочитать общий базисный вектор, удерживаемый объектом класса. */
FVM_Result read_vector3d_axis(FVM_Object &token, const FVM_Value &key, FVM_Value &out);


/* EN: Test whether a class or instance exposes a public member.
 * RU: Проверить наличие открытого члена класса или экземпляра. */
bool vector3d_member(const FVM_Value &key, bool is_static);


/* EN: Return the formal parameter count or NO_METHOD.
 * RU: Вернуть число формальных параметров или NO_METHOD. */
size_t vector3d_arity(const FVM_Value &key, bool is_static);


/* EN: Match an instance name and validate its argument count for a native caller.
 * RU: Сверить имя метода экземпляра и число аргументов нативного вызова. */
FVM_Result vector3d_signature(const FVM_Value &key, size_t count);


/* EN: Specify how to publish a pure calculation on a local coordinate copy.
 * RU: Выбор способа публикации вычисления на локальной копии координат. */
enum Vector3DResult
{
    Vector3DScalar, /* Return the scalar / Вернуть скаляр. */
    Vector3DFresh, /* Construct a new vector / Создать новый вектор. */
    Vector3DUpdate /* Publish the modified copy / Записать изменённую копию. */
};


/* EN: Evaluate a validated numeric instance method key on a copy a with
 * optional vector b, scale or tolerance scalar and fourth-coordinate flag.
 * Store a scalar result in out or undefined for a void update.
 * RU: Вычислить проверенный числовой метод key на копии a с возможным
 * вектором b, масштабом или допуском scalar и флагом четвёртой координаты.
 * Записать в out скаляр либо undefined для изменения без результата. */
Vector3DResult vector3d_evaluate(const FVM_Value &key, Vector3DData &a, const Vector3DData &b,
    double scalar, bool all, FVM_Value &out);


/* EN: Apply AVM2 argument and exception rules to common spatial operations.
 * RU: Применять правила аргументов и исключений AVM2 к пространственным операциям. */
class Vector3DOperation
{
    Activation &frame_; /* Live AVM2 frame for script conversions. */

  public:


    /* EN: Borrow one live frame. / RU: Заимствовать активный кадр. */
    explicit Vector3DOperation(Activation &frame) : frame_(frame)
    {
    }


    /* EN: Convert zero to four supplied coordinates, defaulting omitted values to zero.
     * RU: Привести до четырёх координат, заполнив пропуски нулями. */
    FVM_Result construct(size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Update a writable coordinate or raise a reference error.
     * RU: Изменить доступную для записи координату либо вызвать ошибку ссылки. */
    FVM_Result write(FVM_Object &vector, const FVM_Value &key, const FVM_Value &value);


    /* EN: Dispatch a method on a vector, or a static method for a null receiver.
     * RU: Вызвать метод вектора либо статический метод для нулевого указателя. */
    FVM_Result method(FVM_Object *vector, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
