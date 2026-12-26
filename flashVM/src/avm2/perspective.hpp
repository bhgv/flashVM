/* Copyright (c) 2026 bhgv
 * EN: Expose standalone and clip-bound SWF 10 PerspectiveProjection to AVM2.
 * RU: Предоставить AVM2 автономный и связанный с клипом PerspectiveProjection SWF 10.
 */
#ifndef FVM_AVM2_PERSPECTIVE_HPP
#define FVM_AVM2_PERSPECTIVE_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Activation; /* EN: Rooted call frame. / RU: Кадр вызова под корнем GC. */
struct Matrix3DData; /* EN: Column-major homogeneous projection. / RU: Однородная проекция по столбцам. */


/* EN: Numeric camera state. The independent camera uses the Player's 500-pixel surface.
 * RU: Числовое состояние камеры. Отдельная камера использует поверхность Player шириной 500 пикселей. */
struct ProjectionData
{
    double degrees; /* EN: Horizontal field of view. / RU: Горизонтальный угол обзора. */
    double half_width; /* EN: Half of the projection surface width in pixels. / RU: Половина ширины поверхности проекции в пикселях. */
    double x; /* EN: Copied projection center, horizontal coordinate. / RU: Горизонтальная координата копии центра проекции. */
    double y; /* EN: Copied projection center, vertical coordinate. / RU: Вертикальная координата копии центра проекции. */


    /* EN: Initialize standalone projection defaults. / RU: Задать начальную автономную проекцию. */
    ProjectionData();


    /* EN: Return the focal length in pixels at the current width and field of view.
     * RU: Получить фокусное расстояние в пикселях при текущей ширине и угле обзора. */
    float focus() const;


    /* EN: Replace output with the projection matrix. Centering belongs to the display transform.
     * RU: Записать матрицу проекции в output. Центрирование выполняет преобразование сцены. */
    void matrix(Matrix3DData &output) const;
};


/* EN: Borrow an owner-local projection from value or return null.
 * RU: Заимствовать локальную проекцию из value или вернуть ноль. */
ProjectionData *projection_value(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Read a new bound proxy for a local projection, or null if absent.
 * Assignment copies numeric settings from the source rather than binding it.
 * RU: Прочитать новую связанную обёртку локальной проекции либо null.
 * Присваивание копирует параметры источника, не привязывая его. */
FVM_Result read_projection_transform(FVM_Object &target, FVM_Value &out);
FVM_Result write_projection_transform(FVM_Object &target, FVM_Value value);


/* EN: Recognize projection properties and methods by exact public key.
 * RU: Распознать свойства и методы проекции по точному открытому имени. */
bool projection_member(const FVM_Value &key);


/* EN: Resolve AS3 calls on a rooted projection in the calling domain.
 * RU: Выполнить вызовы AS3 удерживаемой проекции в домене вызывающего кода. */
class ProjectionOperation
{
    Activation &frame_; /* EN: Active conversion and exception context. / RU: Активный контекст преобразования и исключения. */

  public:


    /* EN: Borrow the caller's frame. / RU: Заимствовать кадр вызывающего кода. */
    explicit ProjectionOperation(Activation &frame) : frame_(frame)
    {
    }


    /* EN: Construct a default instance in out, rejecting any supplied arguments.
     * RU: Создать экземпляр в out при отсутствии аргументов, иначе вернуть ошибку. */
    FVM_Result construct(size_t count, FVM_Value &out);


    /* EN: Read the current receiver, copying the center into a fresh Point.
     * RU: Прочитать текущий receiver, копируя центр в новый Point. */
    FVM_Result read(FVM_Object &receiver, const FVM_Value &key, FVM_Value &out);


    /* EN: Coerce value before updating the current receiver or clip. Propagate conversion failures.
     * RU: Привести value перед изменением текущего receiver или клипа. Передать ошибки преобразований. */
    FVM_Result write(FVM_Object &receiver, const FVM_Value &key, const FVM_Value &value);


    /* EN: Return a fresh Matrix3D for toMatrix3D, or NOT_FOUND for an unknown key.
     * RU: Вернуть новую Matrix3D для toMatrix3D либо NOT_FOUND для неизвестного key. */
    FVM_Result method(FVM_Object &receiver, const FVM_Value &key, size_t count, FVM_Value &out);
};
}
#endif
