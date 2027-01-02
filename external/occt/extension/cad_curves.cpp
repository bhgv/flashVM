/* Copyright (c) 2027 bhgv
 * EN: Exact conics, arcs and Bezier profiles with ordered wire assembly.
 * RU: Точные коники, дуги и профили Безье со сборкой контуров по порядку.
 */
#include "cad_operations.hpp"
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <gp_Ax2.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Wire.hxx>
#include <BRepTools_WireExplorer.hxx>

namespace fvm_cad
{
namespace
{


/* EN: Read xyz center and nonzero normal from stack positions 1..6.
 * RU: Прочитать центр xyz и ненулевую нормаль с позиций 1..6. */
bool plane(Call &call,gp_Ax2 &axis)
{
    double x,y,z,nx,ny,nz;
    if (!call.number(1,x) || !call.number(2,y) || !call.number(3,z) ||
        !call.number(4,nx) || !call.number(5,ny) || !call.number(6,nz) ||
        (nx==0 && ny==0 && nz==0))
    {
        return false;
    }
    axis=gp_Ax2(gp_Pnt(x,y,z),gp_Dir(nx,ny,nz));
    return true;
}


/* EN: Publish a single exact edge as a wire if its construction succeeded.
 * RU: Выдать точное ребро в виде контура при успешном построении. */
int edge_wire(Call &call,BRepBuilderAPI_MakeEdge &edge)
{
    if (!edge.IsDone())
    {
        return FVM_ERROR;
    }
    BRepBuilderAPI_MakeWire wire(edge.Edge());
    return wire.IsDone() ? call.publish(wire.Wire()) : FVM_ERROR;
}
}


/* EN: Exact full circle at center XYZ, normal XYZ and positive radius.
 * RU: Точная окружность по центру XYZ, нормали XYZ и положительному радиусу. */
int circle(Call &call)
{
    gp_Ax2 axis;
    double radius;
    if (call.count()!=7 || !plane(call,axis) || !call.number(7,radius) || radius<=0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_MakeEdge edge(gp_Circ(axis,radius));
    return edge_wire(call,edge);
}


/* EN: Exact full ellipse with explicit in-plane major axis direction.
 * RU: Точный эллипс с явно заданным направлением большой оси в плоскости. */
int ellipse(Call &call)
{
    gp_Ax2 axis;
    double major,minor,x,y,z;
    if (call.count()!=11 || !plane(call,axis) || !call.number(7,major) ||
        !call.number(8,minor) || major<minor || minor<=0 ||
        !call.number(9,x) || !call.number(10,y) || !call.number(11,z) ||
        (x==0 && y==0 && z==0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    axis.SetXDirection(gp_Dir(x,y,z));
    BRepBuilderAPI_MakeEdge edge(gp_Elips(axis,major,minor));
    return edge_wire(call,edge);
}


/* EN: Circular arc through three distinct non-collinear XYZ points.
 * RU: Дуга окружности по трём различным неколлинеарным точкам XYZ. */
int arc(Call &call)
{
    std::vector<gp_Pnt> points;
    if (call.count()!=1 || !call.points(1,points) || points.size()!=3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    GC_MakeArcOfCircle curve(points[0],points[1],points[2]);
    if (!curve.IsDone())
    {
        return FVM_ERROR;
    }
    BRepBuilderAPI_MakeEdge edge(curve.Value());
    return edge_wire(call,edge);
}


/* EN: Exact non-rational polynomial Bezier curve, 2..16 control points.
 * RU: Точная полиномиальная кривая Безье, 2..16 управляющих точек. */
int bezier(Call &call)
{
    std::vector<gp_Pnt> points;
    if (call.count()!=1 || !call.points(1,points) || points.size()<2 || points.size()>16)
    {
        return FVM_INVALID_ARGUMENT;
    }
    TColgp_Array1OfPnt poles(1,static_cast<int>(points.size()));
    for (size_t i=0;i<points.size();++i)
    {
        poles.SetValue(static_cast<int>(i+1),points[i]);
    }
    Handle(Geom_BezierCurve) curve=new Geom_BezierCurve(poles);
    BRepBuilderAPI_MakeEdge edge(curve);
    return edge_wire(call,edge);
}


/* EN: Join 2..32 connected wires (or edges) in order, preserving exact
 * shape geometry; a disconnected sequence must not yield a partial result.
 * RU: Соединить 2..32 связанных контуров (или рёбер) по порядку, без
 * аппроксимации; при разрыве не выдавать частичный результат. */
int join(Call &call)
{
    if (call.count()<2 || call.count()>32)
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_MakeWire op;
    for (unsigned int i=1;i<=call.count();++i)
    {
        const TopoDS_Shape *shape=call.shape(static_cast<int>(i));
        if (!shape)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (shape->ShapeType()==TopAbs_WIRE)
        {
            BRepTools_WireExplorer edges(TopoDS::Wire(*shape));
            if (!edges.More())
            {
                return FVM_INVALID_ARGUMENT;
            }
            for (;edges.More();edges.Next())
            {
                op.Add(edges.Current());
                if (!op.IsDone())
                {
                    return FVM_ERROR;
                }
            }
        }
        else if (shape->ShapeType()==TopAbs_EDGE)
        {
            op.Add(TopoDS::Edge(*shape));
        }
        else
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!op.IsDone())
        {
            return FVM_ERROR;
        }
    }
    return call.publish(op.Wire());
}
}
