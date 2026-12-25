/* Copyright (c) 2026 bhgv
 * EN: Expose column-major spatial transforms without any AVM2 storage dependencies.
 * RU: Предоставить пространственные преобразования по столбцам независимо от хранилища AVM2.
 */
#ifndef FVM_AVM2_MATRIX3D_MATH_HPP
#define FVM_AVM2_MATRIX3D_MATH_HPP
#include "matrix3d_constants.h"
#include "vector3d_math.hpp"

namespace fvm_avm2
{


/* EN: Keep the coefficient precision and column order of Matrix3D.rawData.
 * RU: Сохранять точность коэффициентов и порядок столбцов Matrix3D.rawData. */
struct Matrix3DData
{
    float values[FVM_MATRIX3D_ELEMENTS]; /* EN: Four consecutive columns including the homogeneous row. / RU: Четыре столбца подряд, включая однородную строку. */


    /* EN: Initialize the unit matrix. / RU: Создать единичную матрицу. */
    Matrix3DData();


    /* EN: Return the translation column with w set to zero.
     * RU: Вернуть столбец переноса с нулевым w. */
    Vector3DData position() const;


    /* EN: Replace the translation without modifying the homogeneous row.
     * RU: Заменить перенос без изменения однородной строки. */
    void set_position(const Vector3DData &value);


    /* EN: Apply other before this matrix when prepend is true, otherwise after.
     * RU: Применить other до текущей матрицы при prepend, иначе после неё. */
    void compose(const Matrix3DData &other, bool prepend);


    /* EN: Translate in object space for prepend, or add directly to position.
     * RU: При prepend сдвинуть в локальных координатах, иначе прибавить к позиции. */
    void translate(const Vector3DData &offset, bool prepend);


    /* EN: Scale columns for prepend, rows for append. Skip the homogeneous component.
     * RU: Масштабировать столбцы для prepend, строки для append, пропуская однородную компоненту. */
    void scale(const Vector3DData &factors, bool prepend);


    /* EN: Apply a rotation in degrees about axis through pivot before or after this transform.
     * RU: Применить поворот в градусах вокруг axis через pivot до или после текущего преобразования. */
    void rotate(double degrees, Vector3DData axis, const Vector3DData &pivot, bool prepend);


    /* EN: Transform a point or displacement ignoring input w. Keep packed xyz input in double precision.
     * RU: Преобразовать точку или смещение без входного w. Сохранить двойную точность для пакета xyz. */
    Vector3DData transform(const Vector3DData &input, bool delta, bool packed = false) const;


    /* EN: Exchange rows and columns. / RU: Поменять местами строки и столбцы. */
    void transpose();


    /* EN: Evaluate the full four-dimensional determinant, including projection terms.
     * RU: Вычислить полный четырёхмерный определитель с учётом проективных членов. */
    double determinant() const;


    /* EN: Replace the matrix by its inverse, leaving a singular matrix unchanged on failure.
     * RU: Заменить матрицу обратной, оставив вырожденную матрицу неизменной при отказе. */
    bool invert();
};
}
#endif
