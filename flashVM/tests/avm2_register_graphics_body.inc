/* Copyright (c) 2027 bhgv
 * EN: Assemble the source drawing fixture with an optional local exception handler.
 * RU: Собрать пример рисования с необязательным локальным обработчиком исключения.
 */


/* EN: Select real contours, typed defaults, dynamic rebinding or admission failures.
 * RU: Выбрать контуры, значения по умолчанию, подмену методов или отказ при входе. */
enum PenCase
{
    PenLines,        /* Move, line, quadratic and cubic segments. */
    PenExpressions,  /* Paired local and literal arguments in all four segments. */
    PenDynamic,      /* A string in a pair must coerce through the original handler. */
    PenChains,       /* Nested expressions and noncommutative operators. */
    PenForward,      /* Dependent assignments, a redefinition and post-call consumers. */
    PenDisplay,      /* The same operations through shape.graphics. */
    PenDeopt,        /* Late string guard after speculative assignments. */
    PenCaught,       /* Catch only the invalid lineTo and read both committed locals. */
    PenCold,         /* First graphics access allocates the pen through the ordinary getter. */
    PenPressure,     /* All eight saved registers, including the last disp8. */
    PenSpill,        /* One ordinary write precedes a separate eight-slot arithmetic region. */
    PenLoopWord,     /* Int32 result, signed conversion at exit. */
    PenLoopNumber,   /* Number and word lanes, direct numeric arguments. */
    PenLoopDisplay,  /* Post-loop arithmetic and an existing shape.graphics. */
    PenLoopMiss,     /* String operand forces normal execution after the loop. */
    PenShapes,       /* All five compound operations. */
    PenStyles,       /* Both defaults, NaN and a consumed void result. */
    PenRebound,      /* A replacement line handler inside a rectangle. */
    PenFailure,      /* The second replacement line fails. */
    PenCoerce,       /* A string coordinate still needs the ordinary call. */
    PenNan,          /* Reject a non-finite local. */
    PenOverflow,     /* Valid coordinates exceed the limit when added. */
    PenArity,        /* Too few arguments for lineTo. */
    PenVersion       /* A SWF 9 file cannot call cubicCurveTo. */
};


/* EN: Compute the line endpoint in a second loop. An Int32 loop produces
 * -24, a mixed loop produces 24. Reuse the counter for the zero ordinate.
 * RU: Получить конец отрезка во внутреннем цикле. Вариант Int32 даёт -24,
 * смешанный цикл даёт 24. Вычесть из счётчика число итераций для нулевой ординаты. */
void loop_contour(Bytes &code, PenCase test)
{
    const unsigned char start[] = {0xd2, 0x24, 0, 0x24, 0, 0x4f, 6, 2, 0x24, 0, 0x63, 5, 0x24, 0, 0x63, 7};
    append(code, start);
    const size_t head = code.size();
    const unsigned char word[] = {0x62, 7, 0x24, 3, 0xc6, 0x63, 7};
    const unsigned char real[] = {0x62, 7, 0x24, 6, 0x2f, 1, 0xa2, 0xa0, 0x63, 7};
    if (test == PenLoopWord)
    {
        append(code, word);
    }
    else
    {
        append(code, real);
    }
    const unsigned char counter[] = {0xc2, 5, 0x62, 5};
    append(code, counter);
    repeat(code, head, 8);
    if (test == PenLoopDisplay)
    {
        const unsigned char display[] = {0x62, 7, 0x24, 2, 0xa3, 0x63, 7, 0xd1, 0x66, 3,
            0x62, 7, 0x62, 7, 0xa0, 0x62, 5, 0x24, 8, 0xa1, 0x46, 7, 2, 0x29};
        append(code, display);
    }
    else
    {
        const unsigned char x[] = {0xd2, 0x62, 7};
        append(code, x);
        if (test == PenLoopWord)
        {
            code.push_back(0x90);
        }
        if (test == PenLoopMiss)
        {
            const unsigned char dynamic[] = {0x62, 6, 0x62, 4, 0xa1};
            append(code, dynamic);
        }
        else
        {
            const unsigned char y[] = {0x62, 5, 0x24, 8, 0xa1};
            append(code, y);
        }
        const unsigned char call[] = {0x4f, 7, 2};
        append(code, call);
    }
    const unsigned char rest[] = {
        0xd2, 0x62, 4, 0x24, 8, 0x24, 12, 0x24, 12, 0x46, 8, 4, 0x29,
        0xd2, 0x24, 8, 0x24, 12, 0x24, 4, 0x24, 8, 0x24, 0, 0x24, 0, 0x4f, 9, 6};
    append(code, rest);
}


/* EN: Cover only the faulting call, so a wrong PC cannot reach this handler.
 * Discard the exception and print the sum of the two assigned coordinates.
 * RU: Защитить только сам вызов, чтобы ошибочная позиция не попала в обработчик.
 * Удалить исключение со стека и вывести сумму двух присвоенных координат. */
void graphics_body(Bytes &abc, Bytes &code, PenCase test, size_t fault)
{
    const size_t handler = code.size();
    if (test == PenCaught)
    {
        const unsigned char recover[] = {0x29, 0xd0, 0x30, 0x5d, 1, 0x62, 7, 0x62, 5, 0xa0, 0x4f, 1, 1, 0x47};
        append(code, recover);
    }
    body(abc, 0, 9, test == PenPressure || test == PenSpill ? 17 : 8, 0, 1, &code[0], code.size());
    if (test == PenCaught)
    {
        abc.resize(abc.size() - 2);
        u30(abc, 1);
        u30(abc, fault);
        u30(abc, fault + 3);
        u30(abc, handler);
        u30(abc, 0);
        u30(abc, 0);
        u30(abc, 0);
    }
}
