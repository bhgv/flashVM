/* Copyright (c) 2026 bhgv
 * EN: Stage AS3 switch selection, clauses and exits for the source parser.
 * RU: Подготавливать выбор, ветви и выходы switch AS3 для парсера.
 */
#ifndef FIR_SOURCE_SWITCH_H
#define FIR_SOURCE_SWITCH_H


/* EN: Start a selection using the already evaluated FIR value selector.
 * RU: Начать выбор с уже вычисленным значением FIR selector. */
void source_switch_begin(int selector);


/* EN: Close prior fallthrough and open the next clause test at the current mark.
 * is_default selects the one clause with no comparison.
 * RU: Замкнуть сквозной переход и открыть проверку новой ветви в текущей позиции.
 * is_default отмечает единственную ветвь без сравнения. */
void source_switch_label(int is_default);


/* EN: Test the evaluated FIR match value, or skip a default during selection
 * when match is negative, then open the code shared by dispatch and fallthrough.
 * RU: Сравнить вычисленное значение FIR match либо пропустить default при
 * отрицательном match, затем открыть общий код для выбора и сквозного перехода. */
void source_switch_body(int match);


/* EN: Route a selection without a match and expose the reachable exit.
 * RU: Направить выбор без совпадения и открыть достижимый выход. */
void source_switch_end(void);

#endif
