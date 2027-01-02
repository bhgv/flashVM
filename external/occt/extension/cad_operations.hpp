/* Copyright (c) 2027 bhgv
 * EN: Modeling operation callbacks using the common stack adapter.
 * RU: Операции моделирования через общий адаптер стека.
 */
#ifndef FVM_CAD_OPERATIONS_HPP
#define FVM_CAD_OPERATIONS_HPP
#include "cad_state.hpp"
#include <TopoDS_Wire.hxx>
namespace fvm_cad
{
int circle(Call &call); /* Exact circle / Точная окружность. */
int ellipse(Call &call); /* Exact ellipse / Точный эллипс. */
int arc(Call &call); /* Circular arc / Дуга окружности. */
int bezier(Call &call); /* Bezier profile / Профиль Безье. */
int join(Call &call); /* Join wires / Соединение контуров. */
int translate(Call &call); /* Translate / Перенос. */
int rotate(Call &call); /* Rotate / Поворот. */
int scale(Call &call); /* Scale / Масштаб. */
int box(Call &call);      /* Rectangular solid / Параллелепипед. */
int wire(Call &call);     /* Polygonal wire / Ломаная. */
int curve(Call &call);    /* Smooth interpolating path / Гладкая кривая. */
int face(Call &call);     /* Planar face / Плоская грань. */
int edge_path(Call &call); /* Exact edge as wire / Точное ребро как проволока. */
int face_at(Call &call);  /* Face by ordinal / Грань по номеру. */
int surface(Call &call);  /* B-spline surface / B-сплайн поверхность. */
int extrude(Call &call);  /* Linear prism / Прямая протяжка. */
int revolve(Call &call);  /* Axis rotation / Вращение. */
int sweep(Call &call);    /* Along a wire / Вдоль линии. */
int sweep_rail_width(Call &call, const TopoDS_Shape &path, const TopoDS_Shape &guide,
    const TopoDS_Wire &section, bool solid); /* Straight guide width / Ширина по прямой. */
int sweep_sections(Call &call); /* Multiple sections / Несколько сечений. */
int loft(Call &call);     /* Through sections / По сечениям. */
int offset(Call &call);   /* Normal surface shift / Смещение поверхности. */
int thicken(Call &call);  /* Build a solid from a surface / Толщина поверхности. */
int prism_limit(Call &call); /* Prism feature with limits / Призма до границ. */
int fuse(Call &call);     /* Union / Объединение. */
int cut(Call &call);      /* Difference / Разность. */
int common(Call &call);   /* Intersection / Пересечение. */
int fillet(Call &call);   /* Round edges / Скруглить рёбра. */
int chamfer(Call &call);  /* Bevel edges / Фаски. */
int volume(Call &call);   /* Solid volume / Объём тела. */
int mesh(Call &call);     /* Tessellation as OBJ / Сетка OBJ. */
}
#endif
