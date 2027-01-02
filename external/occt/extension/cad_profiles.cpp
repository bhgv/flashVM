/* Copyright (c) 2027 bhgv
 * EN: Construct BRep profiles and smooth curves/surfaces from bounded coordinates.
 * RU: Построить контуры BRep и гладкие кривые/поверхности по ограниченным координатам.
 */
#include "cad_operations.hpp"
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <GeomAPI_PointsToBSplineSurface.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <TColgp_HArray1OfPnt.hxx>
#include <TColgp_Array2OfPnt.hxx>
#include <TopoDS.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>

namespace fvm_cad
{


/* EN: Box from origin, three positive lengths. RU: Блок от начала, три положительные длины. */
int box(Call &call)
{
    double x,y,z;
    if (call.count()!=3 || !call.number(1,x) || !call.number(2,y) || !call.number(3,z) ||
        x<=0 || y<=0 || z<=0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepPrimAPI_MakeBox op(x,y,z);
    op.Build();
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Polygon points in XYZ units and explicit closed flag 0/1.
 * RU: Точки ломаной XYZ и явный флаг замыкания 0/1. */
int wire(Call &call)
{
    std::vector<gp_Pnt> points;
    bool closed=false;
    if (call.count()!=2 || !call.points(1,points) || !call.flag(2,closed) ||
        points.size()<(closed ? 3U : 2U))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_MakePolygon op;
    for (size_t i=0;i<points.size();++i)
    {
        op.Add(points[i]);
        if (i && !op.Added())
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (closed)
    {
        op.Close();
    }
    return op.IsDone() ? call.publish(op.Wire()) : FVM_ERROR;
}


/* EN: Interpolate a smooth open or periodic curve through supplied points.
 * Return a wire so it can also serve as the sweep path.
 * RU: Интерполировать гладкую открытую или периодическую кривую по точкам.
 * Вернуть проволоку, пригодную для траектории протяжки. */
int curve(Call &call)
{
    std::vector<gp_Pnt> points;
    bool periodic=false;
    if (call.count()!=2 || !call.points(1,points) || !call.flag(2,periodic) || points.size()<3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Handle(TColgp_HArray1OfPnt) array=new TColgp_HArray1OfPnt(1,static_cast<int>(points.size()));
    for (size_t i=0;i<points.size();++i)
    {
        array->SetValue(static_cast<int>(i+1),points[i]);
    }
    GeomAPI_Interpolate interpolation(array,periodic,1e-7);
    interpolation.Perform();
    if (!interpolation.IsDone())
    {
        return FVM_ERROR;
    }
    BRepBuilderAPI_MakeEdge edge(interpolation.Curve());
    if (!edge.IsDone())
    {
        return FVM_ERROR;
    }
    BRepBuilderAPI_MakeWire op(edge.Edge());
    return op.IsDone() ? call.publish(op.Wire()) : FVM_ERROR;
}


/* EN: Create a planar face from a closed wire.
 * RU: Создать плоскую грань из замкнутой проволоки. */
int face(Call &call)
{
    const TopoDS_Shape *profile=call.count()==1 ? call.shape(1) : 0;
    if (!profile || profile->ShapeType()!=TopAbs_WIRE || !profile->Closed())
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_MakeFace op(TopoDS::Wire(*profile),true);
    return op.IsDone() ? call.publish(op.Face()) : FVM_ERROR;
}


/* EN: Fit a smooth B-spline patch to a rectangular grid of points (u-major).
 * RU: Аппроксимировать гладкую B-сплайн поверхность по сетке (сначала u). */
int surface(Call &call)
{
    double u,v;
    std::vector<gp_Pnt> points;
    if (call.count()!=3 || !call.number(1,u) || !call.number(2,v) ||
        u<4 || v<4 || u>32 || v>32 || std::floor(u)!=u || std::floor(v)!=v ||
        !call.points(3,points) || points.size()!=static_cast<size_t>(u*v))
    {
        return FVM_INVALID_ARGUMENT;
    }
    TColgp_Array2OfPnt grid(1,static_cast<int>(u),1,static_cast<int>(v));
    size_t i=0;
    for (int row=1;row<=u;++row)
    {
        for (int col=1;col<=v;++col)
        {
            grid.SetValue(row,col,points[i++]);
        }
    }
    GeomAPI_PointsToBSplineSurface fit(grid,3,8,GeomAbs_C2,1e-4);
    if (!fit.IsDone())
    {
        return FVM_ERROR;
    }
    BRepBuilderAPI_MakeFace op(fit.Surface(),1e-7);
    return op.IsDone() ? call.publish(op.Face()) : FVM_ERROR;
}

/* EN: Return one 1-based face from the exact shape's topology.
 * RU: Вернуть одну грань по номеру с 1 из топологии точной фигуры. */
int face_at(Call &call)
{
    const TopoDS_Shape *shape=call.count()==2 ? call.shape(1) : 0;
    double index;
    if (!shape || !call.number(2,index) || index<1 || std::floor(index)!=index)
    {
        return FVM_INVALID_ARGUMENT;
    }
    TopTools_IndexedMapOfShape faces;
    TopExp::MapShapes(*shape,TopAbs_FACE,faces);
    return index<=faces.Extent() ? call.publish(faces(static_cast<int>(index))) : FVM_NOT_FOUND;
}
}
