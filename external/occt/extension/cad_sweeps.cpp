/* Copyright (c) 2027 bhgv
 * EN: Exact BRep sweeps, loft, normal offsets and thickness.
 * RU: Точные операции BRep протяжки, переходов, смещения и толщины.
 */
#include "cad_operations.hpp"
#include <algorithm>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepOffsetAPI_MakePipe.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Edge.hxx>
#include <gp_Dir.hxx>
#include <gp_Vec.hxx>
#include <TopoDS.hxx>
#include <BRepFeat_MakePrism.hxx>
#include <BRepLib.hxx>
#include <TopoDS_Solid.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <BRep_Tool.hxx>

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


/* EN: Read a nonzero direction before creating a kernel operation.
 * RU: Прочитать ненулевое направление до создания операции ядра. */
static bool direction(Call &call,int first,gp_Dir &out)
{
    double x,y,z;
    if (!call.number(first,x) || !call.number(first+1,y) || !call.number(first+2,z) ||
        (x==0 && y==0 && z==0))
    {
        return false;
    }
    const double scale=std::max(std::abs(x),std::max(std::abs(y),std::abs(z)));
    out=gp_Dir(x/scale,y/scale,z/scale);
    return true;
}


/* EN: Sweep one to sixteen sections along a common spine, with explicit
 * frame and placement policy. Validate every input before starting the sweep.
 * RU: Протяжка от одного до шестнадцати сечений по общей траектории,
 * с выбором репера и размещения. Проверить все входы до построения. */
int sweep_sections(Call &call)
{
    enum Frame { CorrectedFrenet, Frenet, Discrete, FixedBinormal, Parallel, Guide, Support };
    enum GuideContact { GuideOrientation, GuideTouch, GuideBoundary };
    const unsigned int section_limit=16;
    const TopoDS_Shape *path=call.count()>=6 ? call.shape(1) : 0;
    bool solid=false,contact=false,orthogonal=false;
    double frame;
    if (!path || path->ShapeType()!=TopAbs_WIRE || !call.flag(2,solid) ||
        !call.number(3,frame) || frame<CorrectedFrenet || frame>Support ||
        frame!=std::floor(frame) || !call.flag(4,contact) || !call.flag(5,orthogonal))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const int mode=static_cast<int>(frame);
    unsigned int first=6;
    gp_Dir axis(0,0,1),xdir(1,0,0);
    const TopoDS_Shape *guide=0,*support=0;
    bool length_ratio=false;
    double guide_contact=0;
    if (mode==FixedBinormal || mode==Parallel)
    {
        if (call.count()<9 || !direction(call,6,axis))
        {
            return FVM_INVALID_ARGUMENT;
        }
        first+=3;
    }
    if (mode==Parallel)
    {
        if (call.count()<12 || !direction(call,9,xdir) || axis.IsParallel(xdir,1e-8))
        {
            return FVM_INVALID_ARGUMENT;
        }
        first+=3;
    }
    if (mode==Guide)
    {
        guide=call.count()>=9 ? call.shape(6) : 0;
        if (!guide || guide->ShapeType()!=TopAbs_WIRE || guide->IsSame(*path) ||
            !call.flag(7,length_ratio) || !call.number(8,guide_contact) ||
            (guide_contact!=GuideOrientation && guide_contact!=GuideTouch && guide_contact!=GuideBoundary))
        {
            return FVM_INVALID_ARGUMENT;
        }
        first+=3;
    }
    if (mode==Support)
    {
        support=call.count()>=7 ? call.shape(6) : 0;
        if (!support || support->ShapeType()!=TopAbs_FACE)
        {
            return FVM_INVALID_ARGUMENT;
        }
        // EN: Require actual shared topology. A planar geometric projection is
        // not permission to move a disconnected spine onto its support.
        // RU: Требовать именно общие рёбра. Не считать проекцию на плоскость
        // разрешением перенести постороннюю траекторию на опорную грань.
        TopTools_IndexedMapOfShape support_edges,path_edges;
        TopExp::MapShapes(*support,TopAbs_EDGE,support_edges);
        TopExp::MapShapes(*path,TopAbs_EDGE,path_edges);
        for (int i=1;i<=path_edges.Extent();++i)
        {
            if (!support_edges.Contains(path_edges(i)) || BRep_Tool::Degenerated(TopoDS::Edge(path_edges(i))))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        ++first;
    }
    if (call.count()<first || call.count()-first+1>section_limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::vector<TopoDS_Wire> sections;
    for (unsigned int i=first;i<=call.count();++i)
    {
        const TopoDS_Shape *section=call.shape(static_cast<int>(i));
        if (!section || section->ShapeType()!=TopAbs_WIRE || (solid && !section->Closed()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        sections.push_back(TopoDS::Wire(*section));
    }
    if (mode==Guide && guide_contact==GuideBoundary)
    {
        // EN: The straight rail law needs one explicitly placed section.
        // RU: Для прямых направляющих нужно одно размещённое сечение.
        if (sections.size()!=1 || contact || orthogonal)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return sweep_rail_width(call,*path,*guide,sections[0],solid);
    }
    BRepOffsetAPI_MakePipeShell op(TopoDS::Wire(*path));
    switch (mode)
    {
        case CorrectedFrenet:
            op.SetMode(false);
            break;
        case Frenet:
            op.SetMode(true);
            break;
        case Discrete:
            op.SetDiscreteMode();
            break;
        case FixedBinormal:
            op.SetMode(axis);
            break;
        case Parallel:
            op.SetMode(gp_Ax2(gp_Pnt(0,0,0),axis,xdir));
            break;
        case Guide:
            op.SetMode(TopoDS::Wire(*guide),length_ratio,
                guide_contact==GuideTouch ? BRepFill_Contact : BRepFill_NoContact);
            break;
        case Support:
            if (!op.SetMode(*support))
            {
                return FVM_ERROR;
            }
            break;
    }
    for (size_t i=0;i<sections.size();++i)
    {
        op.Add(sections[i],contact,orthogonal);
    }
    if (!op.IsReady())
    {
        return FVM_ERROR;
    }
    op.Build();
    if (!op.IsDone())
    {
        return FVM_ERROR;
    }
    if (solid)
    {
        if (!op.MakeSolid() || op.Shape().ShapeType()!=TopAbs_SOLID)
        {
            return FVM_ERROR;
        }
        TopoDS_Solid result=TopoDS::Solid(op.Shape());
        return BRepLib::OrientClosedSolid(result) ? call.publish(result) : FVM_ERROR;
    }
    return call.publish(op.Shape());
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
