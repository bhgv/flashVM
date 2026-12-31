/* Copyright (c) 2026 bhgv
 * EN: Assemble and observe nested compiler-shaped branches in a scalar method.
 * RU: Собирать и наблюдать вложенные ветвления формы компилятора в скалярном методе.
 */


/* EN: Set the byte offset from the end of one forward branch to target.
 * RU: Записать смещение в байтах от конца прямого перехода до target. */
void patch_fixture_branch(Bytes &code, size_t opcode, size_t target)
{
    const size_t distance = target - (opcode + 4);
    for (size_t i = 0; i < 3; ++i)
    {
        code[opcode + 1 + i] = static_cast<unsigned char>(distance >> (8 * i));
    }
}


/* EN: Append the nested paths for scenario to code. Seed the inner Boolean
 * with a string and show the final locals after either join. In two cases
 * read a missing value at the inner join or enter that join from outside.
 * The shared-write cases also expose a second local from the same block.
 * RU: Добавить в code вложенные пути для scenario. Поместить строку в слот
 * внутреннего условия и вывести локальные после слияний. В двух случаях
 * прочитать отсутствующее значение или войти во внутреннее слияние извне.
 * Случаи с общим флагом также выводят вторую локальную того же блока. */
void nested_branch(Bytes &code, Scenario scenario)
{
    const unsigned char old[] = {0x2c, 6, 0x63, 5}; /* local 5 = "start" */
    append(code, old);
    const size_t outside = code.size() + 3;
    if (scenario == NestedExternal)
    {
        const unsigned char entry[] = {0xd1, 0x24, 99, 0x13, 0, 0, 0}; /* ifeq at local 1 == 99 */
        append(code, entry);
    }
    const unsigned char outer[] = {
        0xd1, 0x24, 10, 0xaf, 0xd6, 0xd2, 0x11, 4, 0, 0
    };
    const unsigned char jump[] = {0x10, 0, 0, 0};
    append(code, outer);
    const size_t bypass = code.size();
    append(code, jump);
    const bool shared = scenario == NestedShared || scenario == NestedSharedSkipped;
    append_diamond(code, 1, 11, 0xae, scenario == NestedReused ? 2 : 5, 0x11, 3, 4, shared ? 6 : 0);
    if (scenario == NestedExternal)
    {
        patch_fixture_branch(code, outside, code.size());
    }
    const unsigned char inner_join[] = {
        0x62, static_cast<unsigned char>(scenario == NestedUndefined ? 3 : 1), 0x63, 8
    };
    append(code, inner_join);
    const size_t taken = code.size();
    append(code, jump);
    patch_fixture_branch(code, bypass, code.size());
    const unsigned char other[] = {0xc3, 1, 0xd1, 0x63, 8};
    append(code, other);
    append(code, jump);
    patch_fixture_branch(code, taken, code.size());
    const unsigned char result[] = {
        0xd3, 0x2c, 7, 0xa0, 0x62, 4, 0xa0, 0x2c, 7, 0xa0, 0x62, 8, 0xa0,
        0x2c, 7, 0xa0, 0xd2, 0xa0, 0x2c, 7, 0xa0, 0x62, 5, 0xa0
    };
    append(code, result);
    if (shared)
    {
        const unsigned char companion[] = {0x2c, 7, 0xa0, 0x62, 6, 0xa0};
        append(code, companion);
    }
    code.push_back(0x48);
}
