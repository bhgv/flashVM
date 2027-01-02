/* Copyright (c) 2027 bhgv
 * EN: Boolean operations and exact edge treatments.
 * RU: Булевы операции и точное изменение рёбер.
 */
#include "cad_operations.hpp"
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS.hxx>

namespace fvm_cad
{
namespace
{


/* EN: Run one binary algorithm without modifying the input BRep.
 * RU: Выполнить операцию без изменения исходных фигур BRep. */
template<class Algorithm>
int boolean_shape(Call &call)
{
    const TopoDS_Shape *left=call.count()==2 ? call.shape(1) : 0;
    const TopoDS_Shape *right=call.count()==2 ? call.shape(2) : 0;
    if (!left || !right)
    {
        return FVM_INVALID_ARGUMENT;
    }
    TopTools_ListOfShape objects,tools;
    objects.Append(*left);
    tools.Append(*right);
    Algorithm op;
    op.SetArguments(objects);
    op.SetTools(tools);
    op.SetNonDestructive(true);
    op.Build();
    return op.IsDone() && !op.HasErrors() ? call.publish(op.Shape()) : FVM_ERROR;
}


/* EN: Radius or bevel distance; optional 1-based edge ordinal, 0 for all.
 * RU: Радиус или расстояние фаски, необязательный номер ребра с 1, 0 — все. */
template<class Algorithm>
int edge_treatment(Call &call)
{
    const TopoDS_Shape *shape=(call.count()==2 || call.count()==3) ? call.shape(1) : 0;
    double amount,edge=0;
    if (!shape || !call.number(2,amount) || amount<=0 ||
        (call.count()==3 && (!call.number(3,edge) || edge<0 || std::floor(edge)!=edge)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    TopTools_IndexedMapOfShape edges;
    TopExp::MapShapes(*shape,TopAbs_EDGE,edges);
    if (!edges.Extent() || edge>edges.Extent())
    {
        return FVM_INVALID_ARGUMENT;
    }
    Algorithm op(*shape);
    for (int i=1;i<=edges.Extent();++i)
    {
        if (edge==0 || i==edge)
        {
            op.Add(amount,TopoDS::Edge(edges(i)));
        }
    }
    op.Build();
    return op.IsDone() ? call.publish(op.Shape()) : FVM_ERROR;
}
}


/* EN: Union. RU: Объединение. */
int fuse(Call &call)
{
    return boolean_shape<BRepAlgoAPI_Fuse>(call);
}


/* EN: Difference. RU: Разность. */
int cut(Call &call)
{
    return boolean_shape<BRepAlgoAPI_Cut>(call);
}


/* EN: Intersection. RU: Пересечение. */
int common(Call &call)
{
    return boolean_shape<BRepAlgoAPI_Common>(call);
}


/* EN: Round edges. RU: Скруглить рёбра. */
int fillet(Call &call)
{
    return edge_treatment<BRepFilletAPI_MakeFillet>(call);
}


/* EN: Bevel edges. RU: Сделать фаски. */
int chamfer(Call &call)
{
    return edge_treatment<BRepFilletAPI_MakeChamfer>(call);
}
}
