/* Copyright (c) 2027 bhgv
 * EN: Check stack-free numeric Graphics calls on the real retained Shape pen.
 * RU: Проверить числовые вызовы Graphics без стека на настоящем пере объекта Shape.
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
    PenSpill,        /* Nine writes keep the original bytecode path. */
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


#include "avm2_register_graphics_body.inc"


/* EN: Build a public QName call on a real pen. Mix constants with live
 * local operands. A nonzero primitive isolates one shape for raster checks.
 * RU: Вызвать публичный метод настоящего пера с константами и локальными
 * аргументами. Ненулевой primitive выделяет одну фигуру для проверки растра. */
Bytes pen_movie(PenCase test, unsigned long rounds, unsigned int primitive = 0, bool debug = false)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 3};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, 0.5);
    number(abc, 999999);
    const char *names[] = {"trace", "Shape", "graphics", "flash.display", "start",
        "moveTo", "lineTo", "curveTo", "cubicCurveTo", "clear", "beginFill", "endFill",
        "lineStyle", "drawRect", "drawCircle", "drawEllipse", "drawRoundRect",
        "drawRoundRectComplex", "width", "24"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, count + 1 + debug);
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    if (debug)
    {
        string(abc, "Contour.as");
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 4, 0};
    append(abc, spaces);
    u30(abc, count + 1);
    for (size_t i = 1; i <= count; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == 2 ? 2 : 1);
        u30(abc, i);
    }
    const unsigned char script[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    append(abc, script);
    const unsigned char setup[] = {0xd0, 0x30, 0x60, 2, 0x42, 0, 0xd5};
    Bytes code(setup, setup + sizeof(setup));
    if (test == PenCold)
    {
        const unsigned char first[] = {0xd1, 0x66, 3, 0x4f, 10, 0};
        append(code, first);
    }
    const unsigned char locals[] = {0xd1, 0x66, 3, 0xd6, 0x24, 0, 0xd7, 0x24, 24, 0x63, 4, 0x28, 0x63, 5, 0x2c, 20, 0x63, 6};
    append(code, locals);
    if (test == PenDeopt)
    {
        const unsigned char initial[] = {0x62, 4, 0x63, 7};
        append(code, initial);
    }
    if (rounds > 2)
    {
        const unsigned char warm[] = {0xd2, 0x4f, 10, 0};
        append(code, warm);
    }
    const unsigned char start[] = {0x5d, 1, 0x2c, 5, 0x4f, 1, 1};
    append(code, start);
    size_t fault = 0;
    const size_t head = code.size();
    if (test <= PenShapes || test == PenCoerce)
    {
        const unsigned char fill[] = {0xd2, 0x4f, 10, 0, 0xd2, 0x24, 42, 0x2f, 1, 0x4f, 11, 2};
        append(code, fill);
    }
    if (test == PenLines || test == PenVersion)
    {
        const unsigned char lines[] = {
            0xd2, 0x24, 0, 0x24, 0, 0x4f, 6, 2,
            0xd2, 0x62, 4, 0x24, 0, 0x4f, 7, 2,
            0xd2, 0x62, 4, 0x24, 8, 0x24, 12, 0x24, 12, 0x46, 8, 4, 0x29,
            0xd2, 0x24, 8, 0x24, 12, 0x24, 4, 0x24, 8, 0x24, 0, 0x24, 0, 0x4f, 9, 6};
        append(code, lines);
    }
    else if (test == PenExpressions || test == PenDynamic)
    {
        /* EN: Same contour as PenLines. Exercise both sides, a mixed layout,
         * and the extra operand of the last cubic argument.
         * RU: Контур PenLines с разными порядками операндов, смешанными
         * аргументами и парой в конце кубической кривой. */
        unsigned char pairs[] = {
            0xd2, 0x62, 4, 0x62, 4, 0xa1, 0x24, 0, 0x4f, 6, 2,
            0xd2, 0x62, 4, 0x24, 0, 0xa1, 0x24, 0, 0x24, 0, 0xa0, 0x4f, 7, 2,
            0xd2, 0x24, 0, 0x62, 4, 0xa0, 0x24, 8, 0x62, 4, 0x2f, 1, 0xa2,
                0x62, 4, 0x24, 2, 0xa3, 0x46, 8, 4, 0x29,
            0xd2, 0x24, 8, 0x24, 12, 0x24, 4, 0x24, 8, 0x24, 0, 0x62, 4, 0x24, 0, 0xa2, 0x4f, 9, 6};
        if (test == PenDynamic)
        {
            pairs[2] = 6;
        }
        append(code, pairs);
    }
    else if (test == PenChains)
    {
        /* EN: Build the same contour with right-nested and balanced arithmetic.
         * RU: Построить тот же контур с правой вложенностью и парными поддеревьями. */
        const unsigned char chains[] = {
            0xd2, 0x62, 4, 0x62, 4, 0x24, 2, 0xa2, 0x24, 2, 0xa3, 0xa1, 0x24, 0, 0x4f, 6, 2,
            0xd2, 0x62, 4, 0x24, 3, 0xa2, 0x24, 4, 0x24, 1, 0xa1, 0xa3,
            0x62, 4, 0x24, 8, 0x24, 3, 0xa2, 0xa1, 0x4f, 7, 2,
            0xd2, 0x24, 6, 0x62, 4, 0x24, 6, 0xa3, 0xa2, 0x24, 8, 0x62, 4, 0x2f, 1, 0xa2,
            0x62, 4, 0x24, 6, 0x24, 3, 0xa3, 0xa3, 0x46, 8, 4, 0x29,
            0xd2, 0x24, 8, 0x24, 12, 0x24, 4, 0x24, 8, 0x24, 0, 0x62, 4, 0x24, 0, 0x24, 0, 0xa0, 0xa2, 0x4f, 9, 6};
        append(code, chains);
    }
    else if (test == PenForward || test == PenDisplay || test == PenDeopt || test == PenCold || test == PenCaught)
    {
        /* EN: Assign half = 12, eighth = 8, redefine half and reuse both
         * after lineTo. A late guard on the second argument must be atomic.
         * RU: Получить 12 и 8, перезаписать 12 и прочитать оба результата
         * после lineTo. Отказ на втором аргументе не должен менять кадр. */
        const unsigned char direct[] = {0xd2};
        const unsigned char display[] = {0xd1, 0x66, 3};
        const unsigned char move[] = {0x24, 0, 0x24, 0, 0x4f, 6, 2};
        unsigned char prefix[] = {0x62, 4, 0x24, 2, 0xa3, 0x75, 0x63, 7};
        const unsigned char dependent[] = {0x62, 7, 0x24, 4, 0xa1, 0x63, 5, 0x62, 7, 0x90, 0x90, 0x63, 7};
        unsigned char line[] = {0x62, 7, 0x62, 7, 0xa0, 0x62, 4, 0x62, 4, 0xa1, 0x4f, 7, 2};
        const unsigned char curve[] = {0x62, 4, 0x62, 5, 0x62, 7, 0x62, 7, 0x46, 8, 4, 0x29};
        const unsigned char cubic[] = {0x62, 5, 0x62, 7, 0x62, 5, 0x24, 2, 0xa3,
            0x62, 5, 0x24, 0, 0x24, 0, 0x4f, 9, 6};
        if (test == PenDeopt)
        {
            /* EN: A partial write would halve the first coordinate twice on fallback.
             * RU: При частичной записи возврат дважды поделил бы первую координату пополам. */
            prefix[1] = 7;
            line[6] = 6;
        }
        if (test == PenCaught)
        {
            line[7] = 0x24;
            line[8] = 0;
            line[9] = 0xa3; /* A nonfinite coordinate forces the throwing path. */
        }
        Bytes receiver;
        if (test == PenDisplay || test == PenCold)
        {
            append(receiver, display);
        }
        else
        {
            append(receiver, direct);
        }
        code.insert(code.end(), receiver.begin(), receiver.end());
        append(code, move);
        append(code, prefix);
        if (debug)
        {
            const unsigned char inside[] = {0xf1, static_cast<unsigned char>(count + 1), 0xf0, 41};
            append(code, inside);
        }
        append(code, dependent);
        if (debug)
        {
            const unsigned char call[] = {0xf0, 42};
            append(code, call);
        }
        code.insert(code.end(), receiver.begin(), receiver.end());
        append(code, line);
        fault = code.size() - 3;
        code.insert(code.end(), receiver.begin(), receiver.end());
        append(code, curve);
        code.insert(code.end(), receiver.begin(), receiver.end());
        append(code, cubic);
    }
    else if (test == PenPressure || test == PenSpill)
    {
        /* EN: Exercise each destination, ending in xmm15. Read the resulting
         * coordinates again after the call to check publication.
         * RU: Занять все регистры до xmm15. Повторно прочитать координаты
         * после вызова для проверки записи в кадр. */
        const unsigned char move[] = {0xd2, 0x24, 0, 0x24, 0, 0x4f, 6, 2};
        append(code, move);
        const unsigned char values[] = {0, 12, 4, 8, 0, 0, 8, 24, 1};
        for (unsigned int i = 0; i < (test == PenPressure ? 8U : 9U); ++i)
        {
            const unsigned char assign[] = {0x24, values[i], 0x75, 0x63, static_cast<unsigned char>(8 + i)};
            append(code, assign);
        }
        const unsigned char segments[] = {
            0xd2, 0x62, 15, 0x62, 8, 0x4f, 7, 2,
            0xd2, 0x62, 15, 0x62, 14, 0x62, 9, 0x62, 9, 0x46, 8, 4, 0x29,
            0xd2, 0x62, 14, 0x62, 9, 0x62, 10, 0x62, 11, 0x62, 12, 0x62, 13, 0x4f, 9, 6};
        append(code, segments);
    }
    else if (test == PenShapes)
    {
        if (!primitive || primitive == 1)
        {
            const unsigned char rect[] = {
                0xd2, 0x24, 0, 0x24, 0, 0x62, 4, 0x24, 16, 0x4f, 14, 4};
            append(code, rect);
        }
        if (!primitive || primitive == 2)
        {
            const unsigned char circle[] = {
                0xd2, 0x24, 8, 0x24, 8, 0x24, 4, 0x4f, 15, 3};
            append(code, circle);
        }
        if (!primitive || primitive == 3)
        {
            const unsigned char ellipse[] = {
                0xd2, 0x24, 4, 0x24, 2, 0x24, 8, 0x24, 12, 0x4f, 16, 4};
            append(code, ellipse);
        }
        if (!primitive || primitive == 4)
        {
            const unsigned char rounded[] = {
                0xd2, 0x24, 2, 0x24, 2, 0x24, 16, 0x24, 12, 0x24, 4, 0x4f, 17, 5};
            append(code, rounded);
        }
        if (!primitive || primitive == 5)
        {
            const unsigned char complex_rect[] = {
                0xd2, 0x24, 2, 0x24, 2, 0x24, 16, 0x24, 12, 0x24, 1, 0x24, 2, 0x24, 3, 0x24, 4, 0x4f, 18, 8};
            append(code, complex_rect);
        }
    }
    else if (test == PenStyles)
    {
        const unsigned char styles[] = {
            0xd2, 0x24, 2, 0x25, 42, 0x2f, 1, 0x4f, 13, 3, 0xd2, 0x4f, 13, 0,
            0xd2, 0x24, 7, 0x4f, 11, 1,
            0xd2, 0x24, 0, 0x24, 0, 0x62, 4, 0x24, 8, 0x24, 4, 0x62, 5, 0x46, 17, 6, 0x63, 7};
        append(code, styles);
    }
    else if (test == PenRebound || test == PenFailure || test == PenOverflow)
    {
        const unsigned char rect[] = {0xd2, 0x24, 0, 0x24, 0, 0x62, 4, 0x24, 8, 0x46, 14, 4, 0x63, 7};
        append(code, rect);
        if (test == PenOverflow)
        {
            code[head + 1] = 0x2f;
            code[head + 2] = 2;
        }
    }
    else if (test == PenArity)
    {
        const unsigned char missing[] = {0xd2, 0x24, 1, 0x4f, 7, 1};
        append(code, missing);
    }
    else
    {
        const unsigned char dynamic[] = {0xd2, 0x62, 5, 0x24, 8, 0x4f, 7, 2};
        append(code, dynamic);
        if (test == PenCoerce)
        {
            code[code.size() - 6] = 6;
        }
    }
    if (test <= PenShapes || test == PenCoerce)
    {
        const unsigned char end[] = {0xd2, 0x4f, 12, 0};
        append(code, end);
    }
    const unsigned char next[] = {0xc2, 3, 0xd3};
    append(code, next);
    repeat(code, head, rounds);
    const unsigned char width[] = {0x5d, 1, 0xd1, 0x66, 19, 0x4f, 1, 1, 0x47};
    const unsigned char stored[] = {0x5d, 1, 0x62, 7, 0x4f, 1, 1, 0x47};
    if (test == PenStyles || test == PenRebound || test == PenFailure)
    {
        append(code, stored);
    }
    else
    {
        append(code, width);
    }
    graphics_body(abc, code, test, fault);
    Bytes swf = movie(abc, 0);
    swf[3] = test == PenVersion ? 9 : 13;
    return swf;
}


/* EN: Count the replacement calls and optionally fail after a partial shape.
 * RU: Подсчитать вызовы замены и при необходимости отказать посреди фигуры. */
struct PenProbe
{
    unsigned int lines; /* Number of calls seen by the replacement. */
    bool fail;          /* Fail on the second line. */
};


/* [GC:] EN: Verify the ordered endpoints, callback barrier and late return value.
 * RU: Проверить порядок концов отрезков, барьер вызова и возвращаемое значение. */
FVM_Result replaced_line(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args,
                         FVM_Value *out, void *data)
{
    PenProbe &probe = *static_cast<PenProbe *>(data);
    const double x[] = {24, 24, 0, 0};
    const double y[] = {0, 8, 8, 0};
    if (!context->gc_native_depth || count != 2 || probe.lines >= 4 ||
        args[0].number != x[probe.lines] || args[1].number != y[probe.lines])
    {
        return FVM_ERROR;
    }
    ++probe.lines;
    fvm_value_number(out, 37);
    return probe.fail && probe.lines == 2 ? FVM_ERROR : FVM_OK;
}


/* [GC:] EN: Replace just the line method on the actual native prototype.
 * RU: Заменить только метод прямой на настоящем нативном прототипе. */
FVM_Result replace_line(FVM_Context *context, void *data)
{
    FVM_Value klass, prototype;
    if (fvm_get_global(context, "MovieClip", &klass) != FVM_OK ||
        fvm_object_get(context, klass.object, "prototype", &prototype) != FVM_OK)
    {
        return FVM_ERROR;
    }
    return fvm_object_define_method_rooted(context, prototype.object, "lineTo", replaced_line, data, 0);
}


#ifdef FVM_HAS_AGG
/* EN: Collect the retained contour before the pen is closed. The callback
 * observes a complete native path while the caller still owns the clip.
 * RU: Снять готовый контур перед закрытием заливки. Функция видит весь
 * нативный путь, пока вызывающий код удерживает клип. */
struct PenSurface
{
    unsigned char pixels[32 * 24 * 4]; /* RGBA at one pixel per local unit. */
    unsigned int captures;             /* Exactly one endFill callback. */
};


/* [GC:] EN: Render the borrowed clip and supply the original void result.
 * RU: Отрисовать заимствованный клип и вернуть исходное значение void. */
FVM_Result capture_pen(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *,
                       FVM_Value *out, void *data)
{
    PenSurface &image = *static_cast<PenSurface *>(data);
    if (count || !context->gc_native_depth || image.captures)
    {
        return FVM_ERROR;
    }
    ++image.captures;
    FVM_RasterSurface target = {image.pixels, 32, 24, 32 * 4};
    fvm_value_undefined(out);
    return fvm_movieclip_render(context, clip, &target);
}


/* [GC:] EN: Only intercept endFill. Every drawing operation remains eligible.
 * RU: Перехватить только endFill. Все операции построения доступны для JIT. */
FVM_Result install_capture(FVM_Context *context, void *data)
{
    FVM_Value klass, prototype;
    if (fvm_get_global(context, "MovieClip", &klass) != FVM_OK ||
        fvm_object_get(context, klass.object, "prototype", &prototype) != FVM_OK)
    {
        return FVM_ERROR;
    }
    return fvm_object_define_method_rooted(context, prototype.object, "endFill", capture_pen, data, 0);
}


/* EN: Compare each shape separately. A rectangle can cover every other
 * contour in the combined loop. Check the center and the two corner radii.
 * RU: Проверить фигуры по отдельности. В общем цикле прямоугольник может
 * закрывать остальные контуры. Проверить центр и два варианта скругления. */
bool verify_pen_pixels(bool require)
{
    unsigned int rounded_alpha = 0;
    for (unsigned int primitive = 0; primitive <= 13; ++primitive)
    {
        const PenCase cases[] = {PenLines, PenShapes, PenShapes, PenShapes, PenShapes, PenShapes,
            PenExpressions, PenChains, PenForward, PenDisplay, PenDeopt, PenCold, PenPressure, PenSpill};
        const Bytes swf = pen_movie(cases[primitive], 1, primitive);
        PenSurface baseline = PenSurface();
        const Outcome ref = play(swf, Modes[0], 0, install_capture, &baseline);
        const unsigned char *center = baseline.pixels + 4 * (6 * 32 + 8);
        const unsigned int corner = baseline.pixels[4 * (2 * 32 + 2) + 3];
        if (ref.status != FVM_OK || baseline.captures != 1 || center[0] || center[1] ||
            center[2] < 41 || center[2] > 43 || center[3] < 127 || center[3] > 128 ||
            (primitive == 5 && (corner <= rounded_alpha || corner >= center[3])))
        {
            std::fprintf(stderr, "Graphics pixels %u status %d captures %u corner %u\n",
                primitive, ref.status, baseline.captures, corner);
            return false;
        }
        if (primitive == 4)
        {
            rounded_alpha = corner;
        }
        for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
        {
            PenSurface image = PenSurface();
            const Outcome out = play(swf, Modes[i], 0, install_capture, &image);
            if (!general_same_outcome(ref, out) || image.captures != 1 ||
                std::memcmp(image.pixels, baseline.pixels, sizeof(image.pixels)) ||
                (require && !out.regions && i == 2))
            {
                std::fprintf(stderr, "Graphics pixel mismatch %u mode %d\n", primitive, Modes[i]);
                return false;
            }
        }
    }
    return true;
}
#endif


/* EN: Check the result, native entry count, error ID and side effects at
 * every instruction limit including failure inside a compound shape.
 * RU: Сверить ответ, число входов, код исключения и эффекты при каждом
 * лимите команд, включая отказ внутри составной фигуры. */
bool verify_graphics_calls(bool require)
{
#ifdef FVM_HAS_AGG
    if (!verify_pen_pixels(require))
    {
        return false;
    }
#endif
    const unsigned long entries[] = {7, 7, 6, 6, 6, 6, 5, 4, 6, 6, 6, 8, 4, 0, 0, 3, 0, 1, 0, 3};
    for (int id = PenLines; id <= PenVersion; ++id)
    {
        const PenCase test = static_cast<PenCase>(id);
        const Bytes swf = pen_movie(test, 1);
        const bool rebound = test == PenRebound || test == PenFailure;
        const PlaybackSetup setup = rebound ? replace_line : 0;
        unsigned long work = 0;
        for (unsigned long limit = 0; limit <= work; ++limit)
        {
            PenProbe baseline = {0, test == PenFailure};
            const Outcome ref = play(swf, Modes[0], limit, setup, &baseline);
            if (!limit)
            {
                work = ref.work;
                const char *answer = test == PenCaught ? "20" : test == PenStyles ? "undefined" : test == PenRebound ? "37" : "24";
                const int error = test == PenArity ? FVM_AVM2_ARGUMENT_COUNT_ERROR :
                    test == PenVersion ? FVM_AVM2_SEALED_READ_ERROR :
                    test == PenNan || test == PenOverflow ? FVM_AVM2_GRAPHICS_COORDINATE_ERROR : 0;
                if (!work || ref.status != (error ? FVM_EXCEPTION : test == PenFailure ? FVM_ERROR : FVM_OK) ||
                    ref.error != error || baseline.lines != (test == PenRebound ? 4U : test == PenFailure ? 2U : 0U) ||
                    (ref.status == FVM_OK && (ref.lines.size() != 2 || ref.lines.back() != answer)))
                {
                    std::fprintf(stderr, "Graphics oracle %d status %d error %.0f work %lu lines %u\n",
                        id, ref.status, ref.error, work, baseline.lines);
                    return false;
                }
            }
            for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
            {
                PenProbe probe = {0, test == PenFailure};
                const Outcome out = play(swf, Modes[i], limit, setup, &probe);
                if (!general_same_outcome(ref, out) || baseline.lines != probe.lines ||
                    (require && !limit && out.regions != (i == 2 ? entries[id] : 0)))
                {
                    std::fprintf(stderr, "Graphics case %d limit %lu mode %d work %lu/%lu regions %lu lines %u\n",
                        id, limit, Modes[i], ref.work, out.work, out.regions, probe.lines);
                    return false;
                }
            }
        }
    }
    return true;
}
