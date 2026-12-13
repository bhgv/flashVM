/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 TextField and TextFormat to the native text scene and layout.
 * RU: Связать TextField и TextFormat AS3 с нативным текстом сцены и раскладкой.
 */
#ifndef FVM_AVM2_TEXT_FIELD_HPP
#define FVM_AVM2_TEXT_FIELD_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Construct one text node or format in script's context from count rooted arguments.
 * RU: Создать узел текста или формат в контексте script из count удерживаемых аргументов. */
FVM_Result construct_text(class Script &script, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Match a public text property on clip, including authored editable text.
 * RU: Сопоставить публичное свойство текста clip, включая авторское поле. */
bool has_text_property(FVM_Object *clip, const FVM_Value &name);


/* EN: Match one of the public style properties stored by native TextFormat.
 * RU: Сопоставить публичное поле стиля, хранимое нативным TextFormat. */
bool text_format_property(const FVM_Value &name);


/* [GC:] EN: Read or write the identified text property under the owner's barrier.
 * RU: Прочитать или записать свойство текста под барьером владельца. */
FVM_Result read_text_property(FVM_Object &clip, const FVM_Value &name, FVM_Value &out);
FVM_Result write_text_property(FVM_Object &clip, const FVM_Value &name, const FVM_Value &value);


/* EN: Identify one of the classes whose public members are text option constants.
 * RU: Определить класс, открытые члены которого являются текстовыми константами. */
bool text_option_class(GlobalNative id);


/* EN: Read class id's constant by counted name, or return NOT_FOUND.
 * RU: Прочитать константу класса id по имени с длиной либо вернуть NOT_FOUND. */
FVM_Result text_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* EN: Return the text method's arity. Null clip checks the name only.
 * RU: Вернуть арность метода текста. Null clip проверяет только имя. */
size_t text_arity(FVM_Object *clip, const FVM_Value &name);


/* [GC:] EN: Adapt native text methods to AS3 operand coercion.
 * RU: Связать нативные методы текста с приведением операндов AS3. */
class TextOperation
{
    class Activation &frame_; /* Borrowed frame retaining the receiver and arguments. */

  public:


    /* EN: Retain the active frame by reference. RU: Заимствовать активный кадр. */
    explicit TextOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Call name on clip, converting count args and returning out.
     * RU: Вызвать name у clip, привести count аргументов args и вернуть out. */
    FVM_Result call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
