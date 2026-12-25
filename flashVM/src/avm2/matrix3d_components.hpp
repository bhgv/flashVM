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
