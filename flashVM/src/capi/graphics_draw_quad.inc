/* Copyright (c) 2026 bhgv
 * EN: Aligned quad input interpolation; included after interpolate.
 * RU: Интерполяция выровненного квадрата; подключается после interpolate.
 */


/* EN: Align to even framebuffer x and bottom-origin y. Shift edge equations
 * for helpers outside coverage/scissor; all four extrapolations must be valid.
 * The input pixel is independent of sample index; the edge shift preserves
 * the same subpixel sample offset in all four neighboring pixels.
 * RU: Выровнять по чётным x и y от нижней границы цели. Сместить уравнения
 * рёбер для соседей вне покрытия/scissor; все четыре пробы должны быть допустимы.
 * Пиксель независим от номера пробы; смещение сохраняется во всех четырёх. */
static unsigned int quad_inputs(const FvmDrawTarget *target, const ScreenVertex *v,
    const double *edges, size_t pixel, FvmRasterInput *inputs, unsigned int *center)
{
    unsigned int lane, i;
    const unsigned int x = (unsigned int)(pixel % target->width);
    const unsigned int y = target->height - 1U - (unsigned int)(pixel / target->width);
    *center = (x & 1U) | ((y & 1U) << 1);
    for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
    {
        double shifted[3];
        const int dx = (int)(lane & 1U) - (int)(*center & 1U);
        const int dy = (int)(*center >> 1) - (int)(lane >> 1);
        for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
        {
            const ScreenVertex *a = v + (i + 1U) % FVM_DRAW_TRIANGLE_VERTICES;
            const ScreenVertex *b = v + (i + 2U) % FVM_DRAW_TRIANGLE_VERTICES;
            shifted[i] = edges[i] + dx * (a->y - b->y) + dy * (b->x - a->x);
        }
        if (!interpolate(v, shifted, inputs + lane))
        {
            return 0U;
        }
    }
    return 15U;
}
