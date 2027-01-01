/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 scene types and Graphics to the shared native display tree.
 * RU: Связать типы сцены AS3 и Graphics с общим нативным деревом.
 */
#ifndef FVM_AVM2_GRAPHICS_HPP
#define FVM_AVM2_GRAPHICS_HPP
#include "names.hpp"
#include "flashvm/gradient.h"

namespace fvm_avm2
{
class Activation; /* Calling frame owning AS3 argument coercion. */
class Script;     /* Owner script with the active SWF library. */


/* EN: Record the native AS3 base of a clip before its authored constructor runs.
 * RU: Записать нативную базу клипа AS3 до вызова авторского конструктора. */
void mark_display(FVM_Object *clip, GlobalNative id);
GlobalNative display_role(FVM_Object *clip);


/* EN: Check a clip against the native AS3 hierarchy.
 * RU: Проверить клип по иерархии нативных типов AS3. */
bool display_matches(FVM_Object *clip, Type type);


/* [GC:] EN: Allocate one empty drawable node in the current SWF library.
 * RU: Создать пустой узел для рисования в текущем словаре SWF. */
FVM_Result construct_display(Script &script, GlobalNative id, size_t count, FVM_Value &out);


/* [GC:] EN: Allocate one native role in the borrowed same-owner dictionary.
 * On success out must be rooted/published before the next allocation. No guest code.
 * RU: Создать нативную роль в словаре того же владельца. При успехе удержать
 * или опубликовать out до следующей аллокации. Без гостевого кода. */
FVM_Result create_native_display(FVM_Context *context, FVM_Object *library, GlobalNative id, FVM_Value &out);


/* [GC:] EN: Return the stable Graphics handle of a drawable clip.
 * RU: Вернуть постоянный объект Graphics клипа для рисования. */
FVM_Result display_graphics(FVM_Object *clip, FVM_Value &out);


/* [GC:] EN: Borrow a native display receiver only if its existing Graphics handle
 * is usable without an allocation or a guest property lookup.
 * RU: Заимствовать нативный узел только при готовом Graphics без выделения
 * памяти и вызова пользовательского обработчика свойства. */
FVM_Object *cached_display_graphics(Script &script, const FVM_Value &receiver);


/* EN: Borrow the same-context pen's clip or return null.
 * RU: Заимствовать клип пера того же контекста либо вернуть ноль. */
FVM_Object *graphics_owner(FVM_Context *context, const FVM_Value &value);


/* EN: Return the maximum declared arity of a native Graphics method or NO_METHOD.
 * RU: Вернуть максимальное число аргументов метода Graphics либо NO_METHOD. */
size_t graphics_arity(const FVM_Value &key, unsigned int version);


/* [GC:] EN: Call a drawing entry on the native clip prototype without script lookup.
 * RU: Вызвать операцию рисования из нативного прототипа без поиска в скрипте. */
FVM_Result call_native_pen(FVM_Object &clip, const char *name, unsigned int count, const FVM_Value *args, FVM_Value &out);


/* EN: Commit a primitive shape through the native path cursor.
 * RU: Записать простую фигуру через курсор нативного контура. */
FVM_Result draw_graphics_shape(FVM_Object &clip, const FVM_Value &key, const FVM_Value *args, FVM_Value &out);


/* EN: Run a native pen operation with AS3 coercion and shared drawing state.
 * RU: Выполнить операцию пера с приведением AS3 и общим состоянием рисования. */
class GraphicsOperation
{
    Activation &frame_; /* Rooted call operands and shared work state. */


    /* [GC:] EN: Decode typed GraphicsPath inputs and call the shared C ABI.
     * RU: Декодировать типизированный GraphicsPath и вызвать общий C ABI. */
    FVM_Result draw_path(FVM_Object &clip, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Snapshot typed triangle inputs and call the shared retained API.
     * RU: Скопировать типизированный ввод треугольников и вызвать общий API. */
    FVM_Result draw_triangles(FVM_Object &clip, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Snapshot and publish one gradient argument set.
     * RU: Скопировать аргументы градиента и установить готовый стиль. */
    FVM_Result gradient(FVM_Object &clip, bool stroke, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Coerce Shader/Matrix and publish a shared retained paint.
     * RU: Привести Shader/Matrix и опубликовать общий удерживаемый стиль. */
    FVM_Result shader(FVM_Object &clip, bool stroke, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read colors, opacity and positions from three equally sized Arrays.
     * RU: Прочитать цвета, непрозрачность и позиции из трёх массивов одинаковой длины. */
    FVM_Result gradient_stops(const FVM_Value *arrays, FVM_GradientStop *stops, unsigned int &count);

  public:

    /* EN: Borrow frame for one native pen call. / RU: Заимствовать кадр для одного вызова пера. */
    explicit GraphicsOperation(Activation &frame) : frame_(frame)
    {
    }

    /* EN: Translate one supported pen method into native MovieClip operations.
     * RU: Перевести поддерживаемый метод пера в операции нативного MovieClip. */
    FVM_Result method(FVM_Object &clip, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
