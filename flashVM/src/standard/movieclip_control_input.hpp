/* Copyright (c) 2026 bhgv
 * EN: Route prepared pointer input to authored controls in painter order.
 * RU: Доставка подготовленных событий указателя авторским элементам в порядке отрисовки.
 */
#ifndef FVM_MOVIECLIP_CONTROL_INPUT_HPP
#define FVM_MOVIECLIP_CONTROL_INPUT_HPP /* Guard pointer delivery to scene controls. */
#include "../core/execution_work_scope.hpp"


/* [GC:] EN: Read visibility, attachment and masks under the caller's topology guard.
 * RU: Проверить видимость, принадлежность сцене и маски под защитой топологии. */
FVM_Result fvm_movieclip_pointer_visible(FVM_Context *context, FVM_Object *clip, double &x, double &y, bool &visible);


/* [GC:] EN: Test the masks applied directly to clip at world point x,y.
 * RU: Проверить маски непосредственно на clip в мировой точке x,y. */
FVM_Result fvm_movieclip_point_in_masks(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside, bool spatial = false);


/* [GC:] EN: Pick the frontmost target and drive press tracking from the same world point.
 * RU: Выбрать передний элемент и вести захват по той же мировой точке. */
FVM_Result fvm_movieclip_pointer(FVM_Context *context, FVM_Object *root, unsigned long event,
    const fvm_detail::vector<FVM_Object *> &controls, FVM_ExecutionWorkScope &work);
#endif
