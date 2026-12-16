/* Copyright (c) 2026 bhgv
 * EN: Connect the AS3 transfer and exception grammar to FIR lowering.
 * RU: Связать грамматику переходов и исключений AS3 с понижением в FIR.
 */
#ifndef FIR_SOURCE_ABC_FLOW_H
#define FIR_SOURCE_ABC_FLOW_H
#include "fir_abc_project.h"


/* EN: Emit a constructor/method return. A negative value denotes return without expression.
 * RU: Выпустить возврат из конструктора или метода. Отрицательный индекс означает пустой возврат. */
void source_abc_return(int value);


/* EN: Terminate the active branch by throwing the already evaluated AS3 value.
 * RU: Завершить активную ветвь, бросив уже вычисленное значение AS3. */
void source_abc_throw(int value);


/* EN: Promote visible mutable locals and open a protected body. Return its label id.
 * RU: Подготовить изменяемые переменные и открыть защищённое тело. Вернуть id метки. */
int source_abc_try(void);


/* EN: Close the preceding arm and open handler clause of try id. Bind name
 * to the thrown value of type. Return whether the preceding arm was terminal.
 * RU: Закрыть предыдущую ветвь и открыть обработчик clause блока id. Связать
 * name с исключением типа type. Вернуть признак завершения предыдущей ветви. */
int source_abc_catch(int id, int clause, int name, const FirAbcType *type);


/* EN: Join the arms of id. all_closed records whether all preceding arms terminated.
 * RU: Соединить ветви id. all_closed показывает, завершились ли все предыдущие ветви. */
void source_abc_try_end(int id, int all_closed);


/* EN: Preserve a terminal void return or allow the source footer to append one.
 * RU: Сохранить завершающий возврат void или разрешить добавить его в конце. */
void source_abc_void_end(void);

#endif
