/* Copyright (c) 2026 bhgv
 * EN: Lower AVM1 comparisons and short-circuit operand selection.
 * RU: Понижать сравнения AVM1 и выбор операнда с сокращённым вычислением.
 */


/* EN: Save the left operand and only open the branch that needs an RHS.
 * RU: Сохранить левый операнд и открыть ветку вычисления правого. */
int emit_logic_begin(int disjunction, int *cell)
{
    int left = pop();
    const int label = labels++;
    *cell = values++;
    append("    %%v%d: as.slot = as.local %%v%d\n", *cell, left);
    int converted = truth(left);
    append("    if %%v%d, ^logic%d_%s, ^logic%d_%s\n^logic%d_rhs:\n",
        converted, label, disjunction ? "join" : "rhs",
        label, disjunction ? "rhs" : "join", label);
    return label;
}


/* EN: Write the selected RHS on its own branch and read the private slot at the join.
 * RU: Записать выбранный правый операнд в своей ветке и прочитать ячейку после слияния. */
void emit_logic_end(int label, int cell)
{
    int right = pop();
    int result = values++;
    append("    as.store %%v%d, %%v%d\n    jump ^logic%d_join\n^logic%d_join:\n",
        cell, right, label, label);
    append("    %%v%d: any = as.load %%v%d\n", result, cell);
    push(result);
}


/* EN: Encode ordering, equality and negation from a consumed grammar token.
 * RU: Закодировать порядок, равенство и отрицание из прочитанного токена. */
enum ViewRelation
{
    VIEW_LESS,         /* Left is less than right. */
    VIEW_GREATER,      /* Left is greater than right. */
    VIEW_LESS_EQUAL,   /* Left is less than or equal to right. */
    VIEW_GREATER_EQUAL, /* Left is greater than or equal to right. */
    VIEW_EQUAL,        /* AVM1 equality with coercion. */
    VIEW_STRICT,       /* Equality without coercion. */
    VIEW_UNEQUAL,      /* Invert equal. */
    VIEW_NOT_STRICT    /* Invert strict equality. */
};


/* EN: Read the consumed comparison token without changing the scanner or stack.
 * RU: Прочитать токен сравнения без изменений сканера и стека. */
int emit_relation_kind(void)
{
    switch (S_CurrentCh(S_Pos))
    {
    case '<':
        return S_Len == 2 ? VIEW_LESS_EQUAL : VIEW_LESS;
    case '>':
        return S_Len == 2 ? VIEW_GREATER_EQUAL : VIEW_GREATER;
    case '!':
        return S_Len == 3 ? VIEW_NOT_STRICT : VIEW_UNEQUAL;
    default:
        return S_Len == 3 ? VIEW_STRICT : VIEW_EQUAL;
    }
}


/* EN: Compare evaluated operands, then optionally invert the Boolean result.
 * RU: Сравнить вычисленные операнды и при необходимости обратить результат. */
void emit_relation(int operation)
{
    static const char *const operations[] = {
        "as.lt", "as.gt", "as.le", "as.ge", "as.eq", "as.strict_eq", "as.eq", "as.strict_eq"
    };
    int right = pop();
    int left = pop();
    int result = values++;
    append("    %%v%d: bool = %s %%v%d, %%v%d\n", result, operations[operation], left, right);
    if (operation == VIEW_UNEQUAL || operation == VIEW_NOT_STRICT)
    {
        int inverted = values++;
        append("    %%v%d: bool = bool.not %%v%d\n", inverted, result);
        result = inverted;
    }
    push(result);
}
