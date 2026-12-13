/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 views and registration of SWF outline faces.
 * RU: Представления AS3 и регистрация контурных шрифтов SWF.
 */
#ifndef FVM_AVM2_FONT_HPP
#define FVM_AVM2_FONT_HPP
#include "initializer.hpp"

namespace fvm_avm2
{
class Activation;

/* [GC:] EN: Create a Font with an optional managed character link.
 * RU: Создать Font с необязательной управляемой ссылкой на символ. */
FVM_Result make_font(FVM_Context *context, FVM_Object *face, FVM_Object *&out);
FVM_Result construct_font(FVM_Context *context, size_t count, FVM_Value &out);
FVM_Object *font_catalog(const FVM_AVM2Movie &movie);
FVM_Object *font_symbol(const FVM_AVM2Movie &movie, unsigned long id);

/* EN: Inspect native Font properties and method signatures.
 * RU: Получить свойства и сигнатуры методов нативного Font. */
FVM_Result read_font(FVM_Object &font, const FVM_Value &name, FVM_Value &out);
size_t font_arity(const FVM_Value &name, bool static_method);
bool font_property(const FVM_Value &name);

class FontOperation
{
    Activation &frame_; /* EN: Shared call budget. RU: Общий бюджет вызова. */

  public:
    explicit FontOperation(Activation &frame) : frame_(frame) {}

    /* [GC:] EN: Dispatch a method with the current receiver and caller's movie.
     * RU: Вызвать метод с текущим получателем и фильмом вызывающего. */
    FVM_Result call(const FVM_Value &receiver, const FVM_Value &name, size_t count,
        const FVM_Value *args, FVM_Value &out);

  private:
    FVM_Result enumerate(FVM_Value &out);
};
}
#endif
