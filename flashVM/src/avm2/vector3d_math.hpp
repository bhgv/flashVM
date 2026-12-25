/* Copyright (c) 2026 bhgv
 * EN: Shared numerical operations on copied spatial coordinates.
 * RU: Общие числовые операции над копиями пространственных координат.
 */
#ifndef FVM_AVM2_VECTOR3D_MATH_HPP
#define FVM_AVM2_VECTOR3D_MATH_HPP

namespace fvm_avm2
{


/* EN: Keep the homogeneous coordinate independent of Euclidean lengths and products.
 * RU: Отделять однородную координату от евклидовых длин и произведений. */
struct Vector3DData
{
    double x; /* EN: Horizontal component. / RU: Горизонтальная компонента. */
    double y; /* EN: Vertical component. / RU: Вертикальная компонента. */
    double z; /* EN: Depth component. / RU: Компонента глубины. */
    double w; /* EN: Homogeneous coordinate or user data. / RU: Однородная координата или данные пользователя. */


    /* EN: Return the three-component scalar product.
     * RU: Вернуть скалярное произведение трёх координат. */
    double dot(const Vector3DData &v) const;


    /* EN: Return the perpendicular vector with w set to one.
     * RU: Вернуть перпендикулярный вектор с единичным w. */
    Vector3DData cross(const Vector3DData &v) const;


    /* EN: Return the sum with a fresh zero w component.
     * RU: Вернуть сумму с нулевым компонентом w. */
    Vector3DData add(const Vector3DData &v) const;


    /* EN: Subtract v and return a displacement with zero w.
     * RU: Вычесть v и вернуть смещение с нулевым w. */
    Vector3DData subtract(const Vector3DData &v) const;


    /* EN: Return the length of the spatial components.
     * RU: Вернуть длину по пространственным компонентам. */
    double length() const;


    /* EN: Return the unsigned angle in radians, or NaN for zero length.
     * RU: Вернуть неотрицательный угол в радианах или NaN для нулевой длины. */
    double angle(const Vector3DData &v) const;


    /* EN: Scale the spatial components without changing w.
     * RU: Масштабировать пространственные компоненты без изменения w. */
    void scale(double factor);


    /* EN: Normalize a nonzero vector and return its original length.
     * RU: Нормировать ненулевой вектор и вернуть прежнюю длину. */
    double normalize();


    /* EN: Divide the spatial components by w, preserving w itself.
     * RU: Разделить пространственные компоненты на w, сохранив сам w. */
    void project();


    /* EN: Compare the spatial components and optionally w.
     * RU: Сравнить пространственные компоненты и при необходимости w. */
    bool equals(const Vector3DData &v, bool all) const;


    /* EN: Compare xyz differences and, for allFour, the argument's absolute w.
     * RU: Сравнить разности xyz и для allFour модуль w переданного аргумента. */
    bool near_equals(const Vector3DData &v, double tolerance, bool all) const;
};
}
#endif
