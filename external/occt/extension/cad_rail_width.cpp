/* Copyright (c) 2027 bhgv
 * EN: Exact ruled sweep with width determined by two straight rails.
 * RU: Точная линейчатая протяжка с шириной по двум прямым направляющим.
 */
#include "cad_operations.hpp"
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_FindPlane.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepLib.hxx>
#include <BRep_Tool.hxx>
#include <Geom_Plane.hxx>
#include <Precision.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Dir.hxx>
#include <cmath>
#include <gp_Pln.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

namespace fvm_cad
{


/* EN: Read the oriented endpoints of one nondegenerate straight edge of
 * wire. Do not silently flatten a curve or replace a composite path.
 * RU: Прочитать направленные концы одного невырожденного прямого ребра
 * wire. Не заменять кривую или составной путь прямой. */
static bool rail_ends(const TopoDS_Shape &wire, gp_Pnt &first, gp_Pnt &last)
{
    TopTools_IndexedMapOfShape edges;
    TopExp::MapShapes(wire, TopAbs_EDGE, edges);
    if (wire.Closed() || edges.Extent() != 1)
    {
        return false;
    }
    const TopoDS_Edge &edge = TopoDS::Edge(edges(1));
    if (BRep_Tool::Degenerated(edge) || BRepAdaptor_Curve(edge).GetType() != GeomAbs_Line)
    {
        return false;
    }
    TopoDS_Vertex a, b;
    TopExp::Vertices(edge, a, b, true);
    if (a.IsNull() || b.IsNull())
    {
        return false;
    }
    first = BRep_Tool::Pnt(a);
    last = BRep_Tool::Pnt(b);
    return first.Distance(last) > Precision::Confusion();
}


/* EN: Compute the end scale of a noncrossing rail lying in the same radial
 * half-plane at both ends. Require perpendicular end planes; otherwise
 * the linear guide does not prescribe a single linear section homothety.
 * RU: Вычислить конечный масштаб непересекающейся направляющей в одной
 * радиальной полуплоскости. Требовать перпендикулярных торцевых плоскостей. */
static bool width_ratio(const gp_Pnt &start, const gp_Pnt &finish,
    const gp_Pnt &guide_start, const gp_Pnt &guide_finish, double &ratio)
{
    const double tol = Precision::Confusion();
    const gp_Dir axis(gp_Vec(start, finish));
    const gp_Vec a(start, guide_start), b(finish, guide_finish);
    const double w0 = a.Magnitude();
    const double w1 = b.Magnitude();
    if (w0 <= tol || w1 <= tol || std::abs(a.Dot(gp_Vec(axis))) > tol ||
        std::abs(b.Dot(gp_Vec(axis))) > tol || !a.IsParallel(b, Precision::Angular()) ||
        a.Dot(b) <= 0.0)
    {
        return false;
    }
    ratio = w1 / w0;
    return ratio >= 1.0 / CoordinateLimit && ratio <= CoordinateLimit;
}


/* EN: The original section must already be in the first normal plane
 * and touch the guide at its start. Never project or translate it.
 * RU: Исходное сечение уже должно лежать в первой нормальной плоскости
 * и касаться начала направляющей. Без скрытой проекции или переноса. */
static bool initial_section(const TopoDS_Wire &section, const gp_Pnt &start,
    const gp_Pnt &finish, const gp_Pnt &guide_start)
{
    const double tol = Precision::Confusion();
    BRepBuilderAPI_FindPlane plane(section, tol);
    if (!plane.Found())
    {
        return false;
    }
    const gp_Pln support = plane.Plane()->Pln();
    if (support.Distance(start) > tol ||
        !support.Axis().Direction().IsParallel(gp_Dir(gp_Vec(start, finish)), Precision::Angular()))
    {
        return false;
    }
    BRepBuilderAPI_MakeVertex vertex(guide_start);
    BRepExtrema_DistShapeShape distance(vertex.Vertex(), section);
    return distance.IsDone() && distance.Value() <= tol;
}


/* EN: Build a ruled shell/solid by corresponding exact edges of the original
 * wire and its homothetic translated copy. The two straight rails define
 * one linear scale law and cannot ignore a second explicitly supplied
 * profile. No automatic OCCT guide law or geometry approximation is needed.
 * RU: Построить линейчатую оболочку/тело по точным соответствующим рёбрам
 * исходной проволоки и её масштабированной копии. Две прямые направляющие
 * задают один линейный закон масштаба, без автоматического закона OCCT. */
int sweep_rail_width(Call &call, const TopoDS_Shape &path,
    const TopoDS_Shape &guide, const TopoDS_Wire &section, bool solid)
{
    gp_Pnt start, finish, guide_start, guide_finish;
    double ratio = 0.0;
    if (!rail_ends(path, start, finish) || !rail_ends(guide, guide_start, guide_finish) ||
        !width_ratio(start, finish, guide_start, guide_finish, ratio) ||
        !initial_section(section, start, finish, guide_start))
    {
        return FVM_INVALID_ARGUMENT;
    }
    gp_Trsf scale;
    scale.SetScale(start, ratio);
    gp_Trsf translate;
    translate.SetTranslation(gp_Vec(start, finish));
    translate.Multiply(scale);
    BRepBuilderAPI_Transform end(section, translate, true);
    if (!end.IsDone() || end.Shape().ShapeType() != TopAbs_WIRE)
    {
        return FVM_ERROR;
    }
    BRepOffsetAPI_ThruSections op(solid, true, Precision::Confusion());
    op.CheckCompatibility(false);
    op.AddWire(section);
    op.AddWire(TopoDS::Wire(end.Shape()));
    op.Build();
    if (!op.IsDone())
    {
        return FVM_ERROR;
    }
    if (solid)
    {
        if (op.Shape().ShapeType() != TopAbs_SOLID)
        {
            return FVM_ERROR;
        }
        TopoDS_Solid result = TopoDS::Solid(op.Shape());
        return BRepLib::OrientClosedSolid(result) ? call.publish(result) : FVM_ERROR;
    }
    return call.publish(op.Shape());
}
}
