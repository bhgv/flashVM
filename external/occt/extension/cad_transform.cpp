/* Copyright (c) 2027 bhgv
 * EN: Exact local placement of BRep shapes without changing the source handle.
 * RU: Точное позиционирование фигур BRep без изменения исходного handle.
 */
#include "cad_operations.hpp"
#include <BRepBuilderAPI_Transform.hxx>
#include <gp_Trsf.hxx>
#include <gp_Ax1.hxx>
#include <gp_Vec.hxx>

namespace fvm_cad
{
namespace
{


/* EN: Transform an independent copy and publish only a completed BRep.
 * RU: Преобразовать независимую копию, выдать только готовую фигуру. */
int placed(Call &call,const TopoDS_Shape &source,const gp_Trsf &transformation)
{
    BRepBuilderAPI_Transform op(source,transformation,true);
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}
}


/* EN: Translate by a model-unit vector. RU: Перенести вектором в единицах модели. */
int translate(Call &call)
{
    const TopoDS_Shape *shape=call.count()==4 ? call.shape(1) : 0;
    double x,y,z;
    if (!shape || !call.number(2,x) || !call.number(3,y) || !call.number(4,z))
    {
        return FVM_INVALID_ARGUMENT;
    }
    gp_Trsf transform;
    transform.SetTranslation(gp_Vec(x,y,z));
    return placed(call,*shape,transform);
}


/* EN: Rotate about XYZ point and nonzero direction by an angle in radians.
 * RU: Повернуть вокруг точки XYZ и ненулевой оси на угол в радианах. */
int rotate(Call &call)
{
    const TopoDS_Shape *shape=call.count()==8 ? call.shape(1) : 0;
    double x,y,z,dx,dy,dz,angle;
    if (!shape || !call.number(2,x) || !call.number(3,y) || !call.number(4,z) ||
        !call.number(5,dx) || !call.number(6,dy) || !call.number(7,dz) ||
        !call.number(8,angle) || (dx==0 && dy==0 && dz==0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    gp_Trsf transform;
    transform.SetRotation(gp_Ax1(gp_Pnt(x,y,z),gp_Dir(dx,dy,dz)),angle);
    return placed(call,*shape,transform);
}


/* EN: Uniform positive scale about a center XYZ. RU: Равномерный
 * положительный масштаб относительно центра XYZ. */
int scale(Call &call)
{
    const TopoDS_Shape *shape=call.count()==5 ? call.shape(1) : 0;
    double x,y,z,factor;
    if (!shape || !call.number(2,x) || !call.number(3,y) || !call.number(4,z) ||
        !call.number(5,factor) || factor<=0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    gp_Trsf transform;
    transform.SetScale(gp_Pnt(x,y,z),factor);
    return placed(call,*shape,transform);
}
}
