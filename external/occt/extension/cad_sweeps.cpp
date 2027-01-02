/* Copyright (c) 2027 bhgv
 * EN: Exact BRep sweeps, loft, normal offsets and thickness.
 * RU: Точные операции BRep протяжки, переходов, смещения и толщины.
 */
#include "cad_operations.hpp"
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepOffsetAPI_MakePipe.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <gp_Ax1.hxx>
#include <gp_Dir.hxx>
#include <gp_Vec.hxx>
#include <TopoDS.hxx>
#include <BRepFeat_MakePrism.hxx>
#include <BRepLib.hxx>
#include <TopoDS_Solid.hxx>

namespace fvm_cad
{


/* EN: Linear extrusion of an edge, wire or face by a nonzero vector.
 * RU: Прямая протяжка ребра, проволоки или грани ненулевым вектором. */
int extrude(Call &call)
{
    const TopoDS_Shape *profile=call.count()==4 ? call.shape(1) : 0;
    double x,y,z;
    if (!profile || !call.number(2,x) || !call.number(3,y) || !call.number(4,z) ||
        (x==0 && y==0 && z==0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepPrimAPI_MakePrism op(*profile,gp_Vec(x,y,z),true,true);
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Rotate a profile about origin and nonzero axis, with radians in (0,2pi].
 * RU: Вращать контур вокруг начала и ненулевой оси на угол (0,2pi] в радианах. */
int revolve(Call &call)
{
    const TopoDS_Shape *profile=call.count()==8 ? call.shape(1) : 0;
    double x,y,z,dx,dy,dz,angle;
    if (!profile || !call.number(2,x) || !call.number(3,y) || !call.number(4,z) ||
        !call.number(5,dx) || !call.number(6,dy) || !call.number(7,dz) ||
        !call.number(8,angle) || (dx==0 && dy==0 && dz==0) || angle<=0 || angle>2*std::acos(-1.0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepPrimAPI_MakeRevol op(*profile,gp_Ax1(gp_Pnt(x,y,z),gp_Dir(dx,dy,dz)),angle,true);
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Sweep a profile along a continuous wire. OCCT rejects invalid paths.
 * RU: Выполнить протяжку контура вдоль непрерывной проволоки. */
int sweep(Call &call)
{
    const TopoDS_Shape *profile=call.count()==2 ? call.shape(1) : 0;
    const TopoDS_Shape *path=call.count()==2 ? call.shape(2) : 0;
    if (!profile || !path || path->ShapeType()!=TopAbs_WIRE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepOffsetAPI_MakePipe op(TopoDS::Wire(*path),*profile);
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Pass through two or more closed/open wires in order. solid and ruled
 * are 0/1; smooth loft is ruled=0. RU: Переход по двум или более контурам
 * по порядку, solid и ruled — 0/1. Гладкий переход при ruled=0. */
int loft(Call &call)
{
    bool solid=false,ruled=false;
    if (call.count()<4 || call.count()>18 || !call.flag(1,solid) || !call.flag(2,ruled))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepOffsetAPI_ThruSections op(solid,ruled,1e-6);
    for (unsigned int i=3;i<=call.count();++i)
    {
        const TopoDS_Shape *wire=call.shape(static_cast<int>(i));
        if (!wire || wire->ShapeType()!=TopAbs_WIRE || (solid && !wire->Closed()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        op.AddWire(TopoDS::Wire(*wire));
    }
    op.Build();
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Shift a surface/shell along its normal by a signed distance.
 * RU: Смещать поверхность или оболочку вдоль нормали на знаковое расстояние. */
int offset(Call &call)
{
    const TopoDS_Shape *shape=call.count()==2 ? call.shape(1) : 0;
    double distance;
    if (!shape || (shape->ShapeType()!=TopAbs_FACE && shape->ShapeType()!=TopAbs_SHELL) ||
        !call.number(2,distance) || distance==0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepOffsetAPI_MakeOffsetShape op;
    op.PerformBySimple(*shape,distance);
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Close a face/shell to a solid with signed normal thickness.
 * RU: Замкнуть грань или оболочку в тело с заданной толщиной по нормали. */
int thicken(Call &call)
{
    const TopoDS_Shape *shape=call.count()==2 ? call.shape(1) : 0;
    double distance;
    if (!shape || (shape->ShapeType()!=TopAbs_FACE && shape->ShapeType()!=TopAbs_SHELL) ||
        !call.number(2,distance) || distance==0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepOffsetAPI_MakeThickSolid op;
    op.MakeThickSolidBySimple(*shape,distance);
    if (!op.IsDone() || op.Shape().ShapeType()!=TopAbs_SOLID)
    {
        return FVM_ERROR;
    }
    TopoDS_Solid result=TopoDS::Solid(op.Shape());
    return BRepLib::OrientClosedSolid(result) ? call.publish(result) : FVM_ERROR;
}

/* EN: Add/remove a prism feature to a limiting face, optionally starting at
 * another limiting face. Profile and sketch must be faces.
 * RU: Добавить/вычесть призму до ограничивающей грани, при необходимости
 * начиная от другой грани. Профиль и эскиз — грани. */
int prism_limit(Call &call)
{
    if (call.count()!=8 && call.count()!=9)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const TopoDS_Shape *base=call.shape(1),*profile=call.shape(2),*sketch=call.shape(3),*until=call.shape(4);
    const TopoDS_Shape *from=call.count()==9 ? call.shape(9) : 0;
    double x,y,z;
    bool add=false;
    if (!base || !profile || !sketch || !until || profile->ShapeType()!=TopAbs_FACE ||
        sketch->ShapeType()!=TopAbs_FACE || until->ShapeType()!=TopAbs_FACE ||
        (call.count()==9 && (!from || from->ShapeType()!=TopAbs_FACE)) ||
        !call.number(5,x) || !call.number(6,y) || !call.number(7,z) || (x==0 && y==0 && z==0) ||
        !call.flag(8,add))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepFeat_MakePrism op(*base,*profile,TopoDS::Face(*sketch),gp_Dir(x,y,z),add ? 1 : 0,false);
    if (from)
    {
        op.Perform(*from,*until);
    }
    else
    {
        op.Perform(*until);
    }
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}
}
