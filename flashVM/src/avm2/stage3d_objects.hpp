/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage-owned 3D plane and its native CPU graphics device.
 * RU: 3D-плоскость Stage и её нативное графическое CPU-устройство.
 */
#ifndef FVM_AVM2_STAGE3D_OBJECTS_HPP
#define FVM_AVM2_STAGE3D_OBJECTS_HPP
#include "names.hpp"
#include "flashvm/graphics_device.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* EN: Match supported Stage3D instance classes by native identity.
 * RU: Сопоставить классы экземпляров Stage3D по нативному маркеру. */
bool stage3d_class(GlobalNative id);


/* EN: Admit Stage3D for the calling movie's exact version/profile.
 * RU: Допустить Stage3D по точной версии и профилю вызывающего фильма. */
bool stage3d_visible(FVM_Object &stage, FVM_Object *caller);


/* [GC:] EN: Return a rooted, fixed typed snapshot of current Stage3D handles.
 * RU: Вернуть фиксированный типизированный снимок объектов текущей Stage3D. */
FVM_Result read_stage3ds(FVM_Object &stage, FVM_Object *caller, FVM_Value &out);


/* [GC:] EN: Complete one pending request at the owner presentation boundary.
 * RU: Завершить один запрос на границе вывода потока владельца. */
FVM_Result stage3d_render_event(FVM_Object &stage);


/* [GC:] EN: Publish at most one ATF completion per live plane at render.
 * RU: Опубликовать не более одного результата ATF на живую плоскость при render. */
FVM_Result stage3d_atf_render_event(FVM_Object &stage);


/* EN: Retire native devices and pending events before successful movie replacement.
 * RU: Удалить нативные устройства и запросы перед успешной заменой фильма. */
void retire_stage3d(FVM_Context *context);


/* EN: Borrow the live device at index only on the context owner; never allocate.
 * RU: Заимствовать живое устройство index только у владельца, без выделений. */
FVM_GraphicsDevice *stage3d_device(FVM_Context *context, unsigned int index);


/* EN: Return the admitted arity or FVM_AVM2_NO_METHOD.
 * RU: Вернуть допустимую арность либо FVM_AVM2_NO_METHOD. */
size_t stage3d_arity(GlobalNative id, const FVM_Value &name, FVM_Context *context = 0);


/* EN: Match fixed instance properties or methods without executing guest code.
 * RU: Сопоставить фиксированные свойства/методы без исполнения гостевого кода. */
bool stage3d_member(GlobalNative id, const FVM_Value &name, FVM_Context *context = 0);


/* EN: Read a managed Stage3D/Context3D property or NOT_FOUND.
 * RU: Прочитать управляемое свойство Stage3D/Context3D либо NOT_FOUND. */
FVM_Result read_stage3d(FVM_Object &handle, GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Coerce and write a mutable field; reject fixed read-only fields.
 * RU: Преобразовать и записать изменяемое поле; отвергнуть поля только для чтения. */
FVM_Result write_stage3d(FVM_Object &handle, GlobalNative id, const FVM_Value &name, const FVM_Value &value);


/* EN: Return an exact Context3DRenderMode string constant.
 * RU: Вернуть точную строковую константу Context3DRenderMode. */
FVM_Result read_stage3d_mode(const FVM_Value &name, FVM_Value &out);


/* EN: Read an admitted FP11.4 Context3DProfile constant; NOT_FOUND otherwise.
 * RU: Прочитать допущенную константу Context3DProfile FP11.4; иначе NOT_FOUND. */
FVM_Result read_stage3d_profile(FVM_Context *context, const FVM_Value &name, FVM_Value &out);


/* EN: Recognize the three sealed sampler constant classes.
 * RU: Распознать три закрытых класса констант семплера. */
bool stage3d_sampler_class(GlobalNative id);


/* EN: Read the version-admitted constant, or NOT_FOUND.
 * RU: Прочитать допущенную по версии константу либо NOT_FOUND. */
FVM_Result read_stage3d_sampler_constant(FVM_Context *context, GlobalNative id,
    const FVM_Value &name, FVM_Value &out);


/* EN: Identify versioned sealed Stage3D option classes for reflection.
 * RU: Определить закрытые классы констант Stage3D с допуском версий. */
bool stage3d_versioned_constant_class(GlobalNative id);


/* EN: Read a fixed option of an admitted class using the active caller.
 * Return NOT_FOUND for an unavailable name; leave out unchanged.
 * RU: Читать константу допущенного класса по активному вызывающему.
 * Для недоступного имени NOT_FOUND без изменения out. */
FVM_Result read_stage3d_versioned_constant(FVM_Context *context, GlobalNative id,
    const FVM_Value &name, FVM_Value &out);


/* EN: Read texture constants in the current movie, including FP14 RGBA_HALF_FLOAT.
 * Return NOT_FOUND without modifying out for other names.
 * RU: Читать константы текстур для текущего фильма, включая RGBA_HALF_FLOAT FP14.
 * Для других имён NOT_FOUND без изменения out. */
FVM_Result read_stage3d_texture_format(FVM_Context *context, const FVM_Value &name, FVM_Value &out);


/* EN: Read historical compare strings and clear bit constants.
 * RU: Прочитать исторические строки сравнения и биты очистки. */
FVM_Result read_stage3d_depth_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* EN: Read the four historical Context3DTriangleFace constants.
 * RU: Прочитать четыре исторические константы Context3DTriangleFace. */
FVM_Result read_stage3d_triangle_face(const FVM_Value &name, FVM_Value &out);


/* EN: Resolve an exact historical Context3DBlendFactor constant.
 * RU: Разрешить точную историческую константу Context3DBlendFactor. */
FVM_Result read_stage3d_blend_factor(const FVM_Value &name, FVM_Value &out);


/* EN: Resolve an exact Context3DStencilAction constant.
 * RU: Разрешить точную константу Context3DStencilAction. */
FVM_Result read_stage3d_stencil_action(const FVM_Value &name, FVM_Value &out);


/* EN: Read VERTEX/FRAGMENT constants of Context3DProgramType.
 * RU: Прочитать константы VERTEX/FRAGMENT Context3DProgramType. */
FVM_Result read_stage3d_program_type(const FVM_Value &name, FVM_Value &out);


/* EN: Read historical vertex input format string constants.
 * RU: Прочитать исторические строковые константы формата атрибутов. */
FVM_Result read_stage3d_vertex_format(const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Execute one supported method on a rooted owner-local handle.
 * RU: Выполнить один поддержанный метод на удерживаемом объекте владельца. */
FVM_Result call_stage3d(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
                        size_t count, const FVM_Value *args, FVM_Value &out, FVM_ExecutionWorkScope &work);

/* EN: Borrow the position/visibility of the live Stage-owned plane; no
 * allocation or guest code. False leaves outputs unchanged.
 * RU: Прочитать положение/видимость живой плоскости Stage без выделений
 * и кода гостя. При false результаты неизменны. */
bool stage3d_placement(FVM_Context *context, unsigned int index, double &x, double &y, bool &visible,
    double &width, double &height);


/* [GC:] EN: Retire cached handles from first inclusive to the old plane count.
 * RU: Удалить кэшированные обёртки от first включительно до прежнего числа. */
void retire_stage3d_from(FVM_Context *context, unsigned int first);

/* [GC:] EN: Retire one lost device, preserving the indexed plane identity.
 * RU: Удалить потерянное устройство, сохраняя идентичность слоя. */
FVM_Result stage3d_host_lose(FVM_Context *context, unsigned int index);
}
#endif
