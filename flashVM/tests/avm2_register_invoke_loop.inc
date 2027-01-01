/* Copyright (c) 2027 bhgv
 * EN: Construct numeric callees with a changing loop condition and early returns.
 * RU: Собирать числовые методы с меняющимся условием цикла и ранними возвратами.
 */

const unsigned char nested_invoke_body[] = {0xd0, 0x30, 0xd1, 0x24, 3, 0xa0, 0x48}; /* return x + 3 */


/* EN: Specify the consumers that record Graphics width, including unordered input.
 * RU: Указать потребителей, измеряющих ширину Graphics, включая неупорядоченный вход. */
bool invoke_drawing(InvokeCase test)
{
    return test < InvokeStatic || test == InvokeLoopDraw || test == InvokeLoopChain || test == InvokeLoopNaN ||
        test == InvokeDependentDraw || test == InvokeStoredDraw;
}


/* EN: Set the three numeric inputs in code. The budget case exceeds one native
 * quantum. The NaN case leaves the early exit as the only terminating condition.
 * RU: Установить три числовых входа в code. Случай бюджета превышает порцию,
 * а при NaN цикл завершается только через ранний выход. */
void invoke_loop_inputs(Bytes &code, InvokeCase test)
{
    const unsigned int inputs[] = {test == InvokeLoopBudget ? 720U : test == InvokeLoopLocal ? 6U : 20U,
        test == InvokeLoopBudget ? 1U : test == InvokeLoopLocal ? 4U : 2U,
        test == InvokeLoopBudget ? 4096U : test == InvokeLoopLocal ? 100U : 15U};
    for (size_t i = 0; i < 3; ++i)
    {
        if (!i && test == InvokeLoopNaN)
        {
            code.push_back(0x28); /* pushnan */
        }
        else
        {
            code.push_back(0x25); /* pushshort */
            u30(code, inputs[i]);
        }
        code.push_back(0x63); /* setlocal */
        u30(code, 4 + i);
    }
}


/* EN: Append a loop that returns sum at exhaustion or twice sum after crossing
 * the bound. chain replaces the latter with a call using the computed sum.
 * mapped supplies a source stop before reading the accumulated local.
 * RU: Дописать цикл, который возвращает сумму или её удвоение после
 * превышения границы. При chain ранний путь вызывает помощник с суммой.
 * mapped задаёт остановку перед чтением накопленной суммы. */
void invoke_loop_body(Bytes &helper, bool chain, bool mapped)
{
    const unsigned char init[] = {0x24, 0, 0x63, 4};
    append(helper, init);
    const size_t head = helper.size();
    const unsigned char test[] = {0x09, 0xd1, 0x24, 0};
    append(helper, test);
    const size_t done = branch(helper, 0x16); /* ifle */
    const unsigned char add[] = {0x62, 4, 0xd2, 0xa0, 0x63, 4, 0x62, 4, 0xd3};
    append(helper, add);
    const size_t early = branch(helper, 0x17); /* ifgt */
    const unsigned char step[] = {0x94, 1}; /* declocal */
    append(helper, step);
    const size_t back = branch(helper, 0x10);
    link(helper, back, head);
    link(helper, done, helper.size());
    const unsigned char ordinary[] = {0x62, 4, 0x48};
    append(helper, ordinary);
    link(helper, early, helper.size());
    if (mapped)
    {
        const unsigned char line[] = {0xf1, 7, 0xf0, 27};
        append(helper, line);
    }
    if (chain)
    {
        const unsigned char nested[] = {0xd0, 0x62, 4, 0x44, 2, 1, 0x48};
        append(helper, nested);
    }
    else
    {
        const unsigned char twice[] = {0x62, 4, 0x24, 2, 0xa2, 0x48};
        append(helper, twice);
    }
}
