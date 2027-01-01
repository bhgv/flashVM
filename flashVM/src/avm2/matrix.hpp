/* Copyright (c) 2026 bhgv
 * EN: Expose typed AS3 affine matrices and borrow their numeric state for rendering.
 * RU: Предоставлять типизированные матрицы AS3 и их числовые данные для рисования.
 */
#ifndef FVM_AVM2_MATRIX_HPP
#define FVM_AVM2_MATRIX_HPP
#include "names.hpp"
#include "flashvm/affine.h"

namespace fvm_avm2
{
class Activation; /* Supplies rooted AS3 conversions for script arguments. */


/* EN: Return the local typed Matrix receiver, or zero for any other value.
 * RU: Вернуть матрицу своего контекста либо ноль для остальных значений. */
FVM_Object *matrix_value(FVM_Context *context, const FVM_Value &value);


/* EN: Read a numeric copy of the six coefficients.
 * RU: Скопировать шесть числовых коэффициентов. */
FVM_Affine matrix_snapshot(const FVM_Object &matrix);


/* EN: Compose second after first with pixel-space translations.
 * RU: Применить вторую матрицу после первой с переносами в пикселях. */
FVM_Affine matrix_concatenate(const FVM_Affine &first, const FVM_Affine &second);


/* EN: Evaluate a validated numeric instance operation on a private copy.
 * values has five cells with omitted optional arguments set to zero.
 * RU: Вычислить проверенную числовую операцию на локальной копии.
 * В values пять ячеек, пропущенные аргументы заполнены нулём. */
FVM_Affine matrix_numeric(FVM_Affine current, const FVM_Value &key, const double *values);


/* EN: Get a coefficient name in AS3 slot order or null beyond the table.
 * RU: Получить имя коэффициента по слоту AS3 либо ноль за границей таблицы. */
const char *matrix_field_name(size_t slot);


/* [GC:] EN: Allocate a typed AS3 Matrix in context from copied pixel-space coefficients.
 * RU: Создать типизированную матрицу AS3 в context из копии коэффициентов в пикселях. */
FVM_Result new_matrix_value(FVM_Context *context, const FVM_Affine &values, FVM_Value &out);


/* EN: Read a coefficient by the counted public key, or return NOT_FOUND.
 * RU: Прочитать коэффициент по ключу с известной длиной, иначе вернуть NOT_FOUND. */
FVM_Result read_matrix(const FVM_Object &matrix, const FVM_Value &key, FVM_Value &out);


/* EN: Return the formal count for a Matrix method, or NO_METHOD.
 * RU: Вернуть число формальных параметров метода матрицы либо NO_METHOD. */
size_t matrix_arity(const FVM_Value &key);


/* EN: Implement a typed constructor, method call or public coefficient write within one frame.
 * RU: Исполнять конструктор, метод или запись открытого коэффициента в текущем кадре. */
class MatrixOperation
{
    Activation &frame_; /* Live AS3 receiver, operands and pending exceptions. */

  public:


    /* EN: Borrow one live AVM2 frame. / RU: Заимствовать кадр AVM2. */
    explicit MatrixOperation(Activation &frame) : frame_(frame)
    {
    }


    /* EN: Coerce numeric constructor args and allocate a matrix with identity defaults.
     * RU: Привести аргументы к числам и создать матрицу с единичными значениями по умолчанию. */
    FVM_Result construct(size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Apply a named typed method to the receiver and return the result in out.
     * RU: Вызвать именованный метод матрицы и сохранить результат в out. */
    FVM_Result method(FVM_Object &matrix, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Coerce and write a known coefficient. Unknown keys raise ReferenceError.
     * RU: Привести и записать известный коэффициент. Неизвестные ключи вызывают ReferenceError. */
    FVM_Result write(FVM_Object &matrix, const FVM_Value &key, const FVM_Value &value);
};
}
#endif
