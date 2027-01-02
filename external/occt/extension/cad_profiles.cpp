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
#include <TopoDS_Edge.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <BRepClass_FaceClassifier.hxx>
#include <TopExp_Explorer.hxx>
#include <gp_Pln.hxx>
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


/* EN: Construct a planar face with zero to 15 interior wires. Normalize
 * each hole relative to the outer face's plane, reject holes whose vertices
 * are outside it, and validate the final topology before publication.
 * RU: Построить плоскую грань с 0..15 внутренними контурами. Нормировать
 * ориентацию отверстий относительно внешнего, отклонить вершины вне его
 * области и проверить конечную топологию. */
int face(Call &call)
{
    const TopoDS_Shape *profile=call.count()>=1 && call.count()<=16 ? call.shape(1) : 0;
    if (!profile || profile->ShapeType()!=TopAbs_WIRE || !profile->Closed())
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_MakeFace op(TopoDS::Wire(*profile),true);
    if (!op.IsDone())
    {
        return FVM_ERROR;
    }
    const TopoDS_Face outer=op.Face();
    const BRepAdaptor_Surface surface(outer);
    if (surface.GetType()!=GeomAbs_Plane)
    {
        return FVM_ERROR;
    }
    const gp_Pln plane=surface.Plane();
    for (unsigned int i=2;i<=call.count();++i)
    {
        const TopoDS_Shape *hole=call.shape(static_cast<int>(i));
        if (!hole || hole->ShapeType()!=TopAbs_WIRE || !hole->Closed())
        {
            return FVM_INVALID_ARGUMENT;
        }
        BRepBuilderAPI_MakeFace planar(TopoDS::Wire(*hole),true);
        if (!planar.IsDone())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const BRepAdaptor_Surface holeSurface(planar.Face());
        if (holeSurface.GetType()!=GeomAbs_Plane ||
            !plane.Axis().Direction().IsParallel(holeSurface.Plane().Axis().Direction(),1e-7) ||
            plane.Distance(holeSurface.Plane().Location())>1e-7)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (TopExp_Explorer v(*hole,TopAbs_VERTEX);v.More();v.Next())
        {
            const gp_Pnt point=BRep_Tool::Pnt(TopoDS::Vertex(v.Current()));
            BRepClass_FaceClassifier classifier(outer,point,1e-7);
            if (plane.Distance(point)>1e-7 || classifier.State()!=TopAbs_IN)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        BRepBuilderAPI_MakeFace inner(plane,TopoDS::Wire(*hole),true);
        if (!inner.IsDone())
        {
            return FVM_ERROR;
        }
        op.Add(TopoDS::Wire(BRepTools::OuterWire(inner.Face()).Reversed()));
        if (!op.IsDone())
        {
            return FVM_ERROR;
        }
    }
    return call.publish(op.Face());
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

/* EN: Select an existing topological edge and wrap it as a one-edge wire.
 * Retain its geometry and surface representation; no reconstruction or mesh.
 * RU: Выбрать существующее топологическое ребро и обернуть в проволоку.
 * Сохранить геометрию и представление на поверхности, без новой кривой/сетки. */
int edge_path(Call &call)
{
    const TopoDS_Shape *shape=call.count()==2 ? call.shape(1) : 0;
    double index;
    if (!shape || !call.number(2,index) || index<1 || std::floor(index)!=index)
    {
        return FVM_INVALID_ARGUMENT;
    }
    TopTools_IndexedMapOfShape edges;
    TopExp::MapShapes(*shape,TopAbs_EDGE,edges);
    if (index>edges.Extent())
    {
        return FVM_NOT_FOUND;
    }
    const TopoDS_Edge &edge=TopoDS::Edge(edges(static_cast<int>(index)));
    if (BRep_Tool::Degenerated(edge))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_MakeWire op(edge);
    return op.IsDone() ? call.publish(op.Wire()) : FVM_ERROR;
}

}
