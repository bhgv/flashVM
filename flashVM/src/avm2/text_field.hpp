/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 TextField and TextFormat to the native text scene and layout.
 * RU: Связать TextField и TextFormat AS3 с нативным текстом сцены и раскладкой.
 */
#ifndef FVM_AVM2_TEXT_FIELD_HPP
#define FVM_AVM2_TEXT_FIELD_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Construct a TextField or Font and validate the passed argument count.
 * RU: Создать TextField или Font и проверить число переданных аргументов. */
FVM_Result construct_text(class Script &script, GlobalNative id, size_t count, FVM_Value &out);


/* EN: Match a public text property on clip, including authored editable text.
 * RU: Сопоставить публичное свойство текста clip, включая авторское поле. */
bool has_text_property(FVM_Object *clip, const FVM_Value &name);


/* [GC:] EN: Read a public TextFormat property, detaching any returned tab-stops Array.
 * RU: Прочитать открытое свойство TextFormat, отделяя возвращаемый массив позиций табуляции. */
FVM_Result read_text_format(FVM_Object &format, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Read or write the identified text property under the owner's barrier.
 * RU: Прочитать или записать свойство текста под барьером владельца. */
FVM_Result read_text_property(FVM_Object &clip, const FVM_Value &name, FVM_Value &out);
FVM_Result write_text_property(FVM_Object &clip, const FVM_Value &name, const FVM_Value &value);


/* [GC:] EN: Apply a host wheel delta to clip when it has a scrollable text field.
 * RU: Применить смещение колеса к clip, если в нём есть прокручиваемое текстовое поле. */
FVM_Result scroll_text_wheel(FVM_Object &clip, double delta);


/* EN: Identify one of the classes whose public members are text option constants.
 * RU: Определить класс, открытые члены которого являются текстовыми константами. */
bool text_option_class(GlobalNative id);


/* EN: Read class id's constant by counted name, or return NOT_FOUND.
 * RU: Прочитать константу класса id по имени с длиной либо вернуть NOT_FOUND. */
FVM_Result text_constant(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* EN: Return the text method's arity. Null clip checks the name only.
 * RU: Вернуть арность метода текста. Null clip проверяет только имя. */
size_t text_arity(FVM_Object *clip, const FVM_Value &name);


/* [GC:] EN: Adapt native text methods to AS3 operand coercion.
 * RU: Связать нативные методы текста с приведением операндов AS3. */
class TextOperation
{
    class Activation &frame_; /* Borrowed frame retaining the receiver and arguments. */

    /* [GC:] EN: Convert source tab stops and publish the completed Array on format.
     * RU: Преобразовать позиции из source и опубликовать готовый Array в format. */
    FVM_Result write_stops(FVM_Object &format, FVM_Object &source);


    /* [GC:] EN: Resolve image in the retained markup revision and return its display object.
     * RU: Разрешить image из удерживаемой разметки и вернуть объект сцены. */
    FVM_Result realize_image(FVM_Object &clip, FVM_Object &field, FVM_Object &state, FVM_Object &image, FVM_Value &out);


  public:


    /* EN: Retain the active frame by reference. RU: Заимствовать активный кадр. */
    explicit TextOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Call name on clip, converting count args and returning out.
     * RU: Вызвать name у clip, привести count аргументов args и вернуть out. */
    FVM_Result call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Resolve the counted ID argument in clip's current HTML field.
     * Return a stable display reference or null in out, on the owning thread.
     * RU: Разрешить ID argument с длиной в текущем поле HTML клипа clip.
     * Вернуть постоянную ссылку либо null в out, в потоке владельца. */
    FVM_Result image_reference(FVM_Object &clip, FVM_Object &field, const FVM_Value &argument, FVM_Value &out);


    /* [GC:] EN: Write a native display property, realizing images in visible HTML fields.
     * RU: Записать нативное свойство сцены и загрузить изображения видимых HTML-полей. */
    FVM_Result write_display(FVM_Object &clip, const FVM_Value &name, bool movieclip, const FVM_Value &value);


    /* [GC:] EN: Create the TextFormat from count rooted constructor arguments.
     * RU: Создать TextFormat из count удерживаемых аргументов конструктора. */
    FVM_Result construct_format(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Apply Player 9 coercion to value and publish it as name on format.
     * RU: Привести value по правилам Player 9 и записать свойство name в format. */
    FVM_Result write_format(FVM_Object &format, const FVM_Value &name, FVM_Value value);
};
}
#endif
