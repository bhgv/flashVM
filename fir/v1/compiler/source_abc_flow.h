/* Copyright (c) 2026 bhgv
 * EN: Connect the AS3 transfer and exception grammar to FIR lowering.
 * RU: Связать грамматику переходов и исключений AS3 с понижением в FIR.
 */
#ifndef FIR_SOURCE_ABC_FLOW_H
#define FIR_SOURCE_ABC_FLOW_H
#include "fir_abc_project.h"
#include "lower.h"


/* EN: Save the already evaluated left operand and open the fallback block.
 * Complete it with source_logic_end. Errors abort publication of the AS3 project.
 * RU: Сохранить вычисленный левый операнд и открыть блок подстановки.
 * Завершить его через source_logic_end. При ошибке проект AS3 не публикуется. */
SourceLogic source_coalesce_begin(int left);


/* EN: Branch on an already evaluated receiver. The null arm returns null.
 * RU: Разветвить код по готовому получателю. Ветвь null возвращает null. */
SourceTernary source_optional_begin(int receiver);


/* EN: Emit a constructor/method return. A negative value denotes return without expression.
 * RU: Выпустить возврат из конструктора или метода. Отрицательный индекс означает пустой возврат. */
void source_abc_return(int value);


/* EN: Terminate the active branch by throwing the already evaluated AS3 value.
 * RU: Завершить активную ветвь, бросив уже вычисленное значение AS3. */
void source_abc_throw(int value);


/* EN: Promote visible mutable locals and stage a protected body. Return its label id.
 * RU: Подготовить изменяемые переменные и открыть черновое тело. Вернуть id метки. */
int source_abc_try(void);


/* EN: Close the preceding arm and open handler clause of try id. Bind name
 * to the thrown value of type. Return whether the preceding arm was terminal.
 * RU: Закрыть предыдущую ветвь и открыть обработчик clause блока id. Связать
 * name с исключением типа type. Вернуть признак завершения предыдущей ветви. */
int source_abc_catch(int id, int clause, int name, const FirAbcType *type);


/* EN: Publish the staged try id with the given catch count. all_closed records
 * preceding terminal arms. has_finally selects an enclosing cleanup handler.
 * RU: Выпустить try id с указанным числом catch. all_closed показывает, что
 * предыдущие ветви завершились. has_finally включает внешний обработчик очистки. */
void source_abc_try_handlers(int id, int clauses, int all_closed, int has_finally);

/* EN: Resume the pending completion after the finally body of id.
 * RU: Продолжить отложенный выход после выполнения finally блока id. */
void source_abc_try_end(int id);


/* EN: Preserve a terminal void return or allow the source footer to append one.
 * RU: Сохранить завершающий возврат void или разрешить добавить его в конце. */
void source_abc_void_end(void);

#endif
