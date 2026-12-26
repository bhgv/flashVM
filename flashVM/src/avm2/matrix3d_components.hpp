/* Copyright (c) 2026 bhgv
 * EN: Represent affine Matrix3D components independently of AVM2 object storage.
 * RU: Представлять аффинные компоненты Matrix3D независимо от хранения объектов AVM2.
 */
#ifndef FVM_AVM2_MATRIX3D_COMPONENTS_HPP
#define FVM_AVM2_MATRIX3D_COMPONENTS_HPP
#include "matrix3d_math.hpp"

namespace fvm_avm2
{


/* EN: Identify the representation of the middle component.
 * RU: Выбрать форму представления среднего компонента. */
enum OrientationStyle
{
    EulerAngles, /* EN: Rotation about X, Y, Z in radians. / RU: Повороты вокруг X, Y, Z в радианах. */
    AxisAngle,   /* EN: Unit direction with radians in w. / RU: Единичное направление с углом в радианах в w. */
    Quaternion   /* EN: Unit quaternion with scalar part in w. / RU: Единичный кватернион со скалярной частью в w. */
};


/* EN: Hold independent spatial values in the public component order.
 * RU: Хранить независимые пространственные значения в принятом порядке. */
struct Matrix3DComponents
{
    Vector3DData position; /* EN: Translation of the origin. / RU: Перенос начала координат. */
    Vector3DData rotation; /* EN: Orientation in the caller's style. / RU: Ориентация в выбранном вызывающим представлении. */
    Vector3DData scale;    /* EN: Column scales. An odd reflection is carried by z. / RU: Масштабы столбцов, нечётное отражение относится к z. */
};


/* EN: Preserve scalar-authored orientation and signed scales separately from raw
 * coefficients. Unit column directions in the rotation frame retain shear and
 * the direction of a temporarily collapsed axis. No GC references.
 * RU: Сохранять заданные скалярами ориентацию и знак масштабов отдельно от
 * коэффициентов. Единичные направления столбцов в базисе поворота сохраняют
 * сдвиг осей и направление временно вырожденной оси. Без ссылок GC. */
struct SpatialBasisState
{
    bool valid;
    double rotation[3]; /* EN: XYZ degrees. / RU: Углы XYZ в градусах. */
    double scale[3]; /* EN: Signed column lengths. / RU: Длины столбцов со знаком. */
    Vector3DData direction[3]; /* EN: Directions in rotation coordinates. / RU: Направления в базисе поворота. */
};


/* EN: Recover a canonical scalar state from a finite raw matrix.
 * RU: Восстановить каноническое состояние скаляров из конечной матрицы. */
void spatial_basis_extract(const Matrix3DData &matrix, SpatialBasisState &out);


/* EN: Stage a new scale or angle, retaining translation, row 3 and shear.
 * Caller passes copies, publishing both only on success.
 * RU: Подготовить новый масштаб или угол с сохранением переноса, строки 3
 * и сдвига осей. Вызывающий передаёт копии и публикует обе лишь при успехе. */
bool spatial_basis_edit(Matrix3DData &matrix, SpatialBasisState &basis,
                        bool rotation, unsigned int axis, double value);


/* EN: Compare the nine linear coefficients without inspecting translation.
 * RU: Сравнить девять линейных коэффициентов независимо от переноса. */
bool spatial_basis_same_linear(const Matrix3DData &matrix, const float *values);


/* EN: Return a unit quaternion for interpolation directly from the scaled block, preserving its sign.
 * RU: Вернуть единичный кватернион для интерполяции из блока с масштабом, сохранив знак. */
Vector3DData matrix3d_raw_quaternion(const Matrix3DData &matrix);


/* EN: Extract independent translation, rotation and scale from matrix into out.
 * Discard perspective and shear. Complete missing directions for collapsed axes.
 * RU: Извлечь из matrix в out перенос, поворот и масштаб без перспективы и сдвига.
 * Для вырожденных осей дополнить недостающие направления. */
void matrix3d_decompose(const Matrix3DData &matrix, OrientationStyle style, Matrix3DComponents &out);


/* EN: Build a fresh affine transform from parts. A bad quaternion returns false without changes.
 * RU: Создать аффинное преобразование из parts. При неверном кватернионе вернуть false без изменений. */
bool matrix3d_recompose(Matrix3DData &matrix, OrientationStyle style, const Matrix3DComponents &parts);
}
#endif
