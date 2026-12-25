/* Copyright (c) 2026 bhgv
 * EN: Expose standalone SWF 10 PerspectiveProjection operations to AVM2.
 * RU: Предоставить AVM2 операции автономного PerspectiveProjection в SWF 10.
 */
#ifndef FVM_AVM2_PERSPECTIVE_HPP
#define FVM_AVM2_PERSPECTIVE_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Activation; /* Rooted call frame. */
struct Matrix3DData; /* Column-major homogeneous projection. */


/* EN: Numeric camera state. The independent camera uses the Player's 500-pixel surface.
 * RU: Числовое состояние камеры. Отдельная камера использует поверхность Player шириной 500 пикселей. */
struct ProjectionData
{
    double degrees; /* Horizontal field of view. */
    double half_width; /* Half of the projection surface width in pixels. */
    double x; /* Copied projection center, horizontal coordinate. */
    double y; /* Copied projection center, vertical coordinate. */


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


/* EN: Recognize projection properties and methods by exact public key.
 * RU: Распознать свойства и методы проекции по точному открытому имени. */
bool projection_member(const FVM_Value &key);


/* EN: Resolve AS3 calls on a rooted projection in the calling domain.
 * RU: Выполнить вызовы AS3 удерживаемой проекции в домене вызывающего кода. */
class ProjectionOperation
{
    Activation &frame_; /* Active conversion and exception context. */

  public:


    /* EN: Borrow the caller's frame. / RU: Заимствовать кадр вызывающего кода. */
    explicit ProjectionOperation(Activation &frame) : frame_(frame)
    {
    }


    /* EN: Construct a default instance in out, rejecting any supplied arguments.
     * RU: Создать экземпляр в out при отсутствии аргументов, иначе вернуть ошибку. */
    FVM_Result construct(size_t count, FVM_Value &out);


    /* EN: Read key from data into out, copying the center into a fresh Point.
     * RU: Прочитать key из data в out, копируя центр в новый Point. */
    FVM_Result read(const ProjectionData &data, const FVM_Value &key, FVM_Value &out);


    /* EN: Coerce and validate value for key before updating data. Propagate conversion failures.
     * RU: Привести и проверить value для key до изменения data. Передать ошибки преобразований. */
    FVM_Result write(ProjectionData &data, const FVM_Value &key, const FVM_Value &value);


    /* EN: Return a fresh Matrix3D for toMatrix3D, or NOT_FOUND for an unknown key.
     * RU: Вернуть новую Matrix3D для toMatrix3D либо NOT_FOUND для неизвестного key. */
    FVM_Result method(const ProjectionData &data, const FVM_Value &key, size_t count, FVM_Value &out);
};
}
#endif
