/* Copyright (c) 2027 bhgv
 * EN: Fold local predicates and their consumers into a single branch in the
 * x64 call plan. Keep ordinary entry labels for every interior instruction.
 * RU: Свернуть локальные предикаты с потребителями в одно ветвление плана
 * x64. Сохранить штатные метки для входа в середину участка.
 */


/* EN: Recognize a reload of the value just stored at code[pc - 1].
 * RU: Проверить чтение значения, только что сохранённого в code[pc - 1]. */
static bool test_reload(const Instruction *code, size_t pc)
{
    return code[pc].opcode == GetLocal && code[pc].index == code[pc - 1].index;
}


/* EN: Finish a local test from pc with the current result already loaded.
 * RU: Завершить с pc проверку с уже загруженным результатом. */
static bool test_tail(const Instruction *code, size_t first, size_t pc, size_t length,
                      unsigned int flags, RegisterDirectSite &site)
{
    if (pc + 2 < length && (code[pc].opcode == Not ||
        (code[pc].opcode == Coerce && code[pc].index == BooleanType)) &&
        code[pc + 1].opcode == SetLocal && test_reload(code, pc + 2))
    {
        flags |= code[pc].opcode == Not ? FVM_TEST_NOT : FVM_TEST_BOOLEAN;
        pc += 3;
    }
    if (pc + 1 < length && code[pc].opcode == SetLocal && code[pc + 1].opcode == GetLocal &&
        (test_reload(code, pc + 1) || code[pc + 1].index == code[pc - 1].index))
    {
        flags |= FVM_TEST_COPY;
        pc += 2;
    }
    if (pc + 1 >= length || (code[pc].opcode != IfTrue && code[pc].opcode != IfFalse) ||
        code[pc].index <= pc || code[pc].index >= length)
    {
        return false;
    }
    const RegisterDirectSite branch(first, 0, pc + 1, code[pc].index, flags, fvm_pen::None);
    site = branch;
    return true;
}


/* EN: Describe a comparison or Boolean conversion ending in a forward
 * branch. A copy before the branch may feed the test from either alias.
 * Return false without changing site on an unrelated load or a partial tail.
 * RU: Описать сравнение или преобразование в Boolean с прямым переходом.
 * После копии ветвление может читать любой из двух слотов. При посторонней
 * загрузке или неполной цепочке вернуть false без изменения site. */
static bool plan_local_test(const Instruction *code, size_t first, size_t length, RegisterDirectSite &site)
{
    if (first + 2 >= length || code[first].opcode != GetLocal)
    {
        return false;
    }
    unsigned int flags = 0;
    size_t pc = first + 1;
    if (code[pc].opcode == GetLocal && pc + 3 < length &&
        (code[pc + 1].opcode == Equals || code[pc + 1].opcode == StrictEquals) &&
        code[pc + 2].opcode == SetLocal && test_reload(code, pc + 3))
    {
        flags |= FVM_TEST_EQUAL;
        pc += 4;
    }
    return test_tail(code, first, pc, length, flags, site);
}


/* EN: Match an indexed result compared with a local, including an optional
 * compiler-generated copy of the other operand. Keep the read's store PC
 * for a side exit before a comparison that can execute guest code.
 * RU: Найти сравнение результата чтения индекса с локальной переменной,
 * в том числе через копию второго операнда. Сохранить вход к записи
 * результата чтения, если сравнение может запустить скрипт. */
static bool plan_index_equal(const Instruction *code, size_t first, size_t store, size_t length,
                             RegisterDirectSite &site)
{
    size_t compare = store + 1;
    if (compare + 1 < length && code[compare].opcode == GetLocal && code[compare + 1].opcode == SetLocal)
    {
        if (code[compare + 1].index == code[store].index)
        {
            return false;
        }
        compare += 2;
    }
    if (compare + 4 >= length || code[compare].opcode != GetLocal || code[compare].index != code[store].index ||
        code[compare + 1].opcode != GetLocal || (compare != store + 1 && code[compare + 1].index != code[compare - 1].index) ||
        (code[compare + 2].opcode != Equals && code[compare + 2].opcode != StrictEquals) ||
        code[compare + 3].opcode != SetLocal)
    {
        return false;
    }
    const unsigned int flags = FVM_READ_LOCAL | FVM_READ_EQUAL | static_cast<unsigned int>(store + 1);
    const RegisterDirectSite read(first, 0, compare + 4, store, flags, fvm_pen::None);
    site = read;
    return true;
}


/* EN: Link one rooted named/indexed read at first to its local consumers.
 * Keep the first store as a separate continuation after a dynamic getter.
 * RU: Связать чтение имени или индекса с first с локальными потребителями.
 * Сохранить вход в первую запись после динамического геттера. */
static bool plan_local_read(const Instruction *code, size_t first, size_t length, RegisterDirectSite &site)
{
    if (first + 3 >= length || code[first].opcode != GetLocal)
    {
        return false;
    }
    if (register_typed_store(code, first + 1, length))
    {
        site = RegisterDirectSite(first, 0, first + 3, 0, FVM_READ_LOCAL | FVM_READ_TYPED);
        return true;
    }
    const bool indexed = code[first + 1].opcode == GetLocal && code[first + 2].opcode == GetPublicLate;
    const size_t store = first + (indexed ? 3 : 2);
    if ((!indexed && code[first + 1].opcode != GetProperty) || store + 1 >= length || code[store].opcode != SetLocal)
    {
        return false;
    }
    if (indexed && plan_index_equal(code, first, store, length, site))
    {
        return true;
    }
    RegisterDirectSite test;
    if (store + 2 < length && test_reload(code, store + 1) &&
        test_tail(code, first, store + 2, length, 0, test) && test.branch < FVM_READ_PCS)
    {
        const unsigned int flags = FVM_READ_LOCAL | FVM_READ_BRANCH |
            (test.leaf * FVM_READ_PCS) | static_cast<unsigned int>(test.branch);
        const RegisterDirectSite read(first, 0, test.exit, store, flags, fvm_pen::None);
        site = read;
        return true;
    }
    const bool copy = store + 3 < length && test_reload(code, store + 1) && code[store + 2].opcode == SetLocal;
    const unsigned int flags = FVM_READ_LOCAL | (copy ? FVM_READ_COPY : 0U);
    const RegisterDirectSite read(first, 0, store + (copy ? 3 : 1), store, flags, fvm_pen::None);
    site = read;
    return true;
}
