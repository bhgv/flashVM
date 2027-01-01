/* Copyright (c) 2027 bhgv
 * EN: Independent CPU wire pixel, clipping, direction and guard-byte checks.
 * RU: Независимая проверка пикселей каркаса CPU, отсечения, направления и защитных байтов.
 */


/* EN: Draw both directions across a 9x9 target between sentinel pixels.
 * A negative expected count asks only for symmetry and the admission bound.
 * RU: Пройти оба направления на поле 9x9 между контрольными пикселями.
 * При отрицательном expected проверять только симметрию и оценку работы. */
bool wire_case(const double *a, const double *b, int expected)
{
    const size_t size = 9U*9U*4U;
    unsigned char forward[size+8] = {};
    unsigned char reverse[size+8] = {};
    fvm_avm2::preview_wire::line(forward+4, 9, 9, a, b);
    fvm_avm2::preview_wire::line(reverse+4, 9, 9, b, a);
    const unsigned char guards[4] = {};
    if (std::memcmp(forward, reverse, sizeof(forward)) ||
        std::memcmp(forward, guards, 4) || std::memcmp(forward+size+4, guards, 4))
    {
        return false;
    }
    const unsigned char cyan[4] = {0x7b,0xe6,0xed,0xff};
    int count = 0;
    for (size_t i = 4; i <= size; i += 4)
    {
        if (!std::memcmp(forward+i, cyan, 4))
        {
            ++count;
        }
        else if (std::memcmp(forward+i, guards, 4))
        {
            return false;
        }
    }
    return (expected < 0 || count == expected) &&
        static_cast<unsigned long>(count) <= fvm_preview::line_samples(a, b, 9, 9);
}


/* EN: Exercise both axes, steep and shallow lines, exact outside edges,
 * degenerate points and subpixel intersections for all four borders.
 * RU: Проверить обе оси, разные наклоны, внешние границы, точки и дробные
 * пересечения всех четырёх сторон. */
bool wire_pixels()
{
    const double points[][2] = {{-16000,4},{16000,4},{4,-16000},{4,16000},{0,0},{9,9},
        {-1,9},{9,-1},{9,0},{0,9},{4.25,4.25},{-2,1.5},{1.5,-2}};
    if (!wire_case(points[0], points[1], 9) || !wire_case(points[2], points[3], 9) ||
        !wire_case(points[4], points[5], 9) || !wire_case(points[6], points[7], 9) ||
        !wire_case(points[5], points[8], 0) || !wire_case(points[5], points[9], 0) ||
        !wire_case(points[10], points[10], 1) || !wire_case(points[11], points[12], 0))
    {
        return false;
    }
    for (int i = -10; i <= 28; ++i)
    {
        for (int j = -10; j <= 28; ++j)
        {
            const double a[2] = {i*0.5,j*0.5};
            for (size_t k = 0; k < sizeof(points)/sizeof(points[0]); ++k)
            {
                if (!wire_case(a, points[k], -1))
                {
                    return false;
                }
            }
        }
    }
    return true;
}
