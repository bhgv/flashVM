/* Copyright (c) 2027 bhgv
 * EN: Measure precise solids and export bounded display triangulation as OBJ.
 * RU: Измерить точные тела и экспортировать ограниченную сетку OBJ.
 */
#include "cad_operations.hpp"
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <Poly_Triangulation.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Dir.hxx>
#include <TopLoc_Location.hxx>
#include <sstream>
#include <locale>
#include <iomanip>

namespace fvm_cad
{


/* EN: Return volume in cubic model units for valid closed solids.
 * RU: Вернуть объём замкнутых тел в кубических единицах модели. */
int volume(Call &call)
{
    const TopoDS_Shape *shape=call.count()==1 ? call.shape(1) : 0;
    if (!shape)
    {
        return FVM_INVALID_ARGUMENT;
    }
    GProp_GProps props;
    BRepGProp::VolumeProperties(*shape,props,true,false,false);
    return std::isfinite(props.Mass()) ? call.numeric(props.Mass()) : FVM_ERROR;
}


/* EN: Mesh a copy using linear and angular deflection. Output OBJ vertices
 * and oriented triangle faces, with no files or graphics dependencies.
 * RU: Триангулировать копию с линейным и угловым отклонением. Выдать OBJ
 * с вершинами и ориентированными гранями без файлов и графических зависимостей. */
int mesh(Call &call)
{
    const TopoDS_Shape *source=call.count()==3 ? call.shape(1) : 0;
    double linear,angular;
    if (!source || !call.number(2,linear) || !call.number(3,angular) ||
        linear<1e-4 || angular<0.01 || angular>std::acos(-1.0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    BRepBuilderAPI_Copy copy(*source,true,false);
    if (!copy.IsDone())
    {
        return FVM_ERROR;
    }
    const TopoDS_Shape shape=copy.Shape();
    BRepMesh_IncrementalMesh tessellate(shape,linear,false,angular,false);
    if (!tessellate.IsDone())
    {
        return FVM_ERROR;
    }
    const size_t maxVertices=300000; /* EN/RU: Vertex cap / предел вершин. */
    const size_t maxTriangles=200000; /* EN/RU: Triangle cap / предел треугольников. */
    size_t vertices=0,triangles=0;
    std::ostringstream obj;
    obj.imbue(std::locale::classic());
    obj<<std::setprecision(17)<<"# FlashVM CAD display mesh\n";
    for (TopExp_Explorer it(shape,TopAbs_FACE);it.More();it.Next())
    {
        const TopoDS_Face face=TopoDS::Face(it.Current());
        TopLoc_Location location;
        const Handle(Poly_Triangulation) poly=BRep_Tool::Triangulation(face,location);
        if (poly.IsNull())
        {
            return FVM_ERROR;
        }
        if (static_cast<size_t>(poly->NbNodes())>maxVertices-vertices ||
            static_cast<size_t>(poly->NbTriangles())>maxTriangles-triangles)
        {
            return FVM_OUT_OF_MEMORY;
        }
        for (int i=1;i<=poly->NbNodes();++i)
        {
            const gp_Pnt point=poly->Node(i).Transformed(location.Transformation());
            obj<<"v "<<point.X()<<' '<<point.Y()<<' '<<point.Z()<<'\n';
        }
        poly->ComputeNormals();
        for (int i=1;i<=poly->NbNodes();++i)
        {
            gp_Dir normal=poly->Normal(i).Transformed(location.Transformation());
            if (face.Orientation()==TopAbs_REVERSED)
            {
                normal.Reverse();
            }
            obj<<"vn "<<normal.X()<<' '<<normal.Y()<<' '<<normal.Z()<<'\n';
        }
        for (int i=1;i<=poly->NbTriangles();++i)
        {
            int a,b,c;
            poly->Triangle(i).Get(a,b,c);
            if (face.Orientation()==TopAbs_REVERSED)
            {
                std::swap(b,c);
            }
            obj<<"f "<<vertices+a<<"//"<<vertices+a<<' '<<vertices+b<<"//"<<vertices+b
                <<' '<<vertices+c<<"//"<<vertices+c<<'\n';
        }
        vertices+=poly->NbNodes();
        triangles+=poly->NbTriangles();
        if (!obj || obj.tellp()>16*1024*1024)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    return triangles ? call.string(obj.str()) : FVM_INVALID_ARGUMENT;
}
}
