/* Copyright (c) 2026 bhgv
 * EN: Recognize the native URLVariables class and its public methods.
 * RU: Распознавать нативный класс URLVariables и его открытые методы.
 */
#ifndef FVM_AVM2_URL_VARIABLES_HPP
#define FVM_AVM2_URL_VARIABLES_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget of a tick. */

namespace fvm_avm2
{
/* EN: Recognize a managed URLVariables value and its method arity.
 * RU: Определить управляемое значение URLVariables и арность метода. */
bool url_variables(FVM_Context *context, const FVM_Value &value);
size_t url_variables_arity(const FVM_Value &name);


/* [GC:] EN: Create URLVariables from a counted string or null. Report
 * malformed pairs as INVALID_ARGUMENT to the data or script caller.
 * RU: Создать URLVariables из строки с длиной либо null. Сообщить
 * вызывающему о неверной паре кодом INVALID_ARGUMENT. */
FVM_Result new_url_variables(FVM_Context *context, FVM_ExecutionWorkScope &work,
                             const FVM_Value &text, FVM_Value &out);


/* [GC:] EN: Run query operations with the active script's coercion and budget.
 * RU: Выполнять операции запроса с приведением типов и бюджетом текущего скрипта. */
class QueryOperation
{
    class Activation &frame_; /* Active caller retaining operands. */

    /* [GC:] EN: Encode a snapshot of the own keys of variables.
     * RU: Закодировать снимок собственных ключей variables. */
    FVM_Result encode(FVM_Object &variables, FVM_Value &out);

  public:

    /* EN: Retain the active caller by reference for the operation.
     * RU: Заимствовать активного вызывающего на время операции. */
    explicit QueryOperation(Activation &frame) : frame_(frame) {}

    /* [GC:] EN: Construct a dynamic object from the optional borrowed first argument.
     * RU: Создать динамический объект из необязательного заимствованного аргумента. */
    FVM_Result construct(size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Invoke a verified method on the rooted receiver with borrowed arguments.
     * RU: Вызвать проверенный метод удерживаемого объекта с заимствованными аргументами. */
    FVM_Result call(FVM_Object &variables, size_t arity, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
