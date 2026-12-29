/* Copyright (c) 2026 bhgv
 * EN: Deterministic reference color rasterization of clipped AGAL triangles.
 * RU: Детерминированная эталонная растеризация цвета отсечённых треугольников AGAL.
 */
#include "graphics_draw_private.h"
#include "graphics_multisample_private.h"
#include "graphics_depth_private.h"
#include "graphics_stencil_private.h"
#include <float.h>
#include <math.h>
#include <string.h>


/* EN: Projected XY, positive reciprocal W and borrowed clip varyings.
 * RU: Экранные XY, положительное обратное W и заимствованные varying. */
typedef struct ScreenVertex
{
    double x; /* Pixel X / Экранный X. */
    double y; /* Pixel Y down / Экранный Y вниз. */
    double inverse_w; /* Reciprocal clip W / Обратное W. */
    const FvmDrawVertex *source; /* Borrowed until raster returns / До возврата. */
} ScreenVertex;


/* EN: Clamp normalized coordinates to the clip box after floating arithmetic.
 * RU: Ограничить нормированные координаты clip-объёмом после вычислений. */
static double unit(double value)
{
    return value < 0.0 ? 0.0 : value > 1.0 ? 1.0 : value;
}


/* EN: Project a clipped vertex into the positive top-left pixel viewport.
 * Reject the W=0 apex, whose projective position is undefined.
 * RU: Спроецировать отсечённую вершину в viewport сверху слева.
 * Отклонить вершину W=0 с неопределённой проекцией. */
static int project(const FvmDrawVertex *source, const FVM_GraphicsRect *viewport, ScreenVertex *out)
{
    const double *p = source->position;
    if (!(p[3] > 0.0))
    {
        return 0;
    }
    out->inverse_w = 1.0 / p[3];
    out->x = viewport->x + unit((p[0] * out->inverse_w + 1.0) * 0.5) * viewport->width;
    out->y = viewport->y + unit((1.0 - p[1] * out->inverse_w) * 0.5) * viewport->height;
    out->source = source;
    return 1;
}


/* EN: Signed edge in top-left screen coordinates, positive interior
 * for clockwise winding. Sample offsets are inside the pixel, not at corners.
 * RU: Знаковое ребро в экранных координатах сверху, внутри положительно
 * при обходе по часовой стрелке. Пробы внутри пикселей. */
static double edge(const ScreenVertex *a, const ScreenVertex *b, double x, double y)
{
    return (b->x - a->x) * (y - a->y) - (b->y - a->y) * (x - a->x);
}


/* EN: Include shared-edge samples only for a top or left oriented edge.
 * RU: Включать пробы общего ребра только для верхнего/левого направления. */
static int top_left(const ScreenVertex *a, const ScreenVertex *b)
{
    return b->y < a->y || (b->y == a->y && b->x > a->x);
}


/* EN: Positive interior or exact top-left edge coverage.
 * RU: Положительная внутренняя область либо точное покрытие top-left. */
static int covered(double value, const ScreenVertex *a, const ScreenVertex *b)
{
    return value > 0.0 || (value == 0.0 && top_left(a, b));
}


/* EN: Round a normalized color component to RGBA8.
 * RU: Округлить нормированную компоненту цвета к RGBA8. */
static unsigned char rgba8(double value)
{
    return (unsigned char)(unit(value) * 255.0 + 0.5);
}


/* EN: Calculate a single channel multiplier from the original RGBA pair.
 * RU: Вычислить множитель канала по исходной паре RGBA. */
static double blend_factor(unsigned int factor, const double *src, const unsigned char *dst,
    unsigned int lane)
{
    switch (factor)
    {
        case FVM_GRAPHICS_FACTOR_ONE: return 1.0;
        case FVM_GRAPHICS_FACTOR_SOURCE_COLOR: return src[lane];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_COLOR: return 1.0 - src[lane];
        case FVM_GRAPHICS_FACTOR_SOURCE_ALPHA: return src[3];
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_ALPHA: return 1.0 - src[3];
        case FVM_GRAPHICS_FACTOR_DESTINATION_COLOR: return dst[lane] / 255.0;
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_COLOR: return 1.0 - dst[lane] / 255.0;
        case FVM_GRAPHICS_FACTOR_DESTINATION_ALPHA: return dst[3] / 255.0;
        case FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA: return 1.0 - dst[3] / 255.0;
        default: return 0.0;
    }
}


/* EN: Blend straight RGBA (not premultiplied), then apply write mask.
 * Fully transparent source over is a no-op, preserving hidden RGB.
 * RU: Смешать прямой RGBA (не premultiplied), затем маска записи.
 * Полностью прозрачный source-over — без изменений скрытого RGB. */
static void write_color(const FVM_GraphicsPipelineState *state, const float *source, unsigned char *dst)
{
    double out[4];
    unsigned int lane;
    for (lane = 0; lane < 4; ++lane)
    {
        out[lane] = unit(source[lane]);
    }
    if (state->blend == FVM_GRAPHICS_BLEND_SOURCE_OVER)
    {
        const double sa = out[3];
        const double da = dst[3] / 255.0;
        const double remain = da * (1.0 - sa);
        if (sa == 0.0)
        {
            return;
        }
        out[3] = sa + remain;
        for (lane = 0; lane < 3; ++lane)
        {
            out[lane] = (out[lane] * sa + dst[lane] / 255.0 * remain) / out[3];
        }
    }
    else if (state->blend >= FVM_GRAPHICS_BLEND_FACTORS_BASE)
    {
        double src[4];
        const unsigned int pair = (unsigned int)state->blend - FVM_GRAPHICS_BLEND_FACTORS_BASE;
        memcpy(src, out, sizeof(src));
        for (lane = 0; lane < 4; ++lane)
        {
            out[lane] = src[lane] * blend_factor(pair / FVM_GRAPHICS_FACTOR_COUNT, src, dst, lane) +
                dst[lane] / 255.0 * blend_factor(pair % FVM_GRAPHICS_FACTOR_COUNT, src, dst, lane);
        }
    }
    for (lane = 0; lane < 4; ++lane)
    {
        if (state->color_mask & (1U << lane))
        {
            dst[lane] = rgba8(out[lane]);
        }
    }
}


#include "graphics_draw_half.inc"


/* EN: Interpolate a center or extrapolated neighbor from the same clipped
 * triangle. A nonpositive reciprocal-W sum or nonfinite result is invalid.
 * RU: Интерполировать центр либо экстраполированного соседа из того же
 * отсечённого треугольника. Неположительная сумма 1/W или Inf/NaN — отказ. */
static int interpolate(const ScreenVertex *v, const double *edges, FvmRasterInput *input)
{
    double weights[3];
    double sum = 0.0;
    unsigned int i;
    unsigned int reg;
    unsigned int lane;
    for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        weights[i] = edges[i] * v[i].inverse_w;
        sum += weights[i];
    }
    if (!(sum > 0.0))
    {
        return 0;
    }
    for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        weights[i] /= sum;
    }
    for (reg = 0; reg < FVM_GRAPHICS_AGAL2_VARYINGS; ++reg)
    {
        for (lane = 0; lane < FVM_DRAW_VERTEX_LANES; ++lane)
        {
            double value = 0.0;
            for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
            {
                value += weights[i] * v[i].source->varying[reg][lane];
            }
            if (!(value >= -FLT_MAX && value <= FLT_MAX))
            {
                return 0;
            }
            input->varyings[reg][lane] = (float)value;
        }
    }
    return 1;
}


/* EN: Offset edge equations by one pixel to obtain neighbor inputs even
 * across an uncovered edge. Invalid extrapolation drops only that sample.
 * RU: Сместить уравнения рёбер на пиксель для соседей даже вне покрытия.
 * Недопустимая экстраполяция отключает только данного соседа. */
static unsigned int fragment_inputs(const FvmDrawTarget *target, const ScreenVertex *v,
    const double *edges, FvmRasterInput *inputs)
{
    unsigned int sample;
    unsigned int i;
    unsigned int valid = FVM_FRAGMENT_CENTER;
    memset(inputs, 0, sizeof(*inputs) * (target->helper_steps ? FVM_FRAGMENT_SAMPLES : 1U));
    if (!interpolate(v, edges, inputs))
    {
        return 0;
    }
    if (target->helper_steps)
    {
        for (sample = 1; sample < FVM_FRAGMENT_SAMPLES; ++sample)
        {
            double shifted[3];
            for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
            {
                const ScreenVertex *a = v + (i + 1U) % FVM_DRAW_TRIANGLE_VERTICES;
                const ScreenVertex *b = v + (i + 2U) % FVM_DRAW_TRIANGLE_VERTICES;
                shifted[i] = edges[i] + (sample == 1U ? a->y - b->y : b->x - a->x);
            }
            if (interpolate(v, shifted, inputs + sample))
            {
                valid |= 1U << sample;
            }
        }
    }
    return valid;
}


#include "graphics_draw_quad.inc"


#include "graphics_draw_depth_test.inc"


/* EN: Interpolate varying registers with reciprocal W, invoke the bound
 * fragment plan, honor discard. Scratch output only, error propagated.
 * RU: Интерполировать varying через обратное W, вызвать фрагментный план,
 * учесть discard. Только scratch; ошибка передаётся. */
static FVM_Result fragment(FvmDrawTarget *target, const ScreenVertex *v,
    const double *edges, size_t sample_index, const FVM_GraphicsStencilFaceState *face)
{
    unsigned long depth = 0UL;
    float shader_depth = 0.0f;
    float extra[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U][4];
    float (*extra_out)[4] = target->color_mask != 1U ? extra : NULL;
    unsigned char *depth_pixel = NULL;
    FVM_GraphicsStencilAction stencil_action = FVM_GRAPHICS_STENCIL_KEEP;
    int pass = 1;
    FvmRasterInput inputs[FVM_DERIVATIVE_SAMPLES];
    FVM_GraphicsShaderOutputs2 output;
    unsigned int i;
    unsigned int valid;
    unsigned int center = 0;
    FVM_Result result;
    if (target->depth)
    {
        double area = 0.0;
        double z = 0.0;
        /* EN: Window z/w is affine in screen barycentrics, unlike varying.
         * RU: Экранный z/w аффинен в экранных барицентриках, в отличие от varying. */
        for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
        {
            area += edges[i];
            z += edges[i] * v[i].source->position[2] * v[i].inverse_w;
        }
        if (!(area > 0.0))
        {
            return FVM_ERROR;
        }
        depth = fvm_draw_depth_value(z / area);
        depth_pixel = target->depth + sample_index * FVM_DRAW_DEPTH_STRIDE;
        if (!target->shader_depth)
        {
            pass = test_fragment_depth(target, face, depth_pixel, depth, &stencil_action);
        }
        if (!pass && stencil_action == FVM_GRAPHICS_STENCIL_KEEP)
        {
            return FVM_OK;
        }
    }
    valid = target->derivative_quad ? quad_inputs(target, v, edges, sample_index / target->sample_count, inputs, &center) :
        fragment_inputs(target, v, edges, inputs);
    if (!valid)
    {
        return FVM_INVALID_ARGUMENT;
    }
    output.struct_size = sizeof(output);
    /* EN: Bound both static shader visits and texel reads before execution,
     * including helper lanes, even if a later KIL discards the fragment.
     * RU: До исполнения ограничить команды и чтения текселей, включая
     * соседей, даже при последующем KIL. */
    result = fvm_draw_charge_shader(target, target->fragment_steps,
        target->helper_steps, target->texture_reads_per_fragment);
    if (result != FVM_OK)
    {
        return result;
    }
    result = target->derivative_quad ? fvm_graphics_program_run_quad(target->device, inputs, center, &output, &shader_depth, extra_out) :
        fvm_graphics_program_run_raster(target->device, inputs, valid, &output, &shader_depth, extra_out);
    if (result == FVM_OK && !output.discarded)
    {
        if (depth_pixel && target->shader_depth)
        {
            depth = fvm_draw_depth_value(shader_depth);
            pass = test_fragment_depth(target, face, depth_pixel, depth, &stencil_action);
        }
        if (depth_pixel && stencil_action != FVM_GRAPHICS_STENCIL_KEEP)
        {
            fvm_draw_stencil_update(&target->stencil, stencil_action, depth_pixel + FVM_DRAW_STENCIL_OFFSET);
        }
        if (pass)
        {
            result = write_target_color(target, output.output, target->pixels, sample_index, 0);
            for (i = 1U; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS && result == FVM_OK; ++i)
            {
                if (target->extra_pixels[i - 1U])
                {
                    result = write_target_color(target, extra[i - 1U], target->extra_pixels[i - 1U], sample_index, i);
                }
            }
            if (result != FVM_OK)
            {
                return result;
            }
            if (depth_pixel && target->state.depth_write)
            {
                fvm_draw_depth_write(depth_pixel, depth);
            }
        }
    }
    return result;
}


/* EN: Compute the integer bounding rectangle of three inside-viewport
 * vertices, intersect with the configured scissor. Exclusive right/bottom.
 * RU: Целый охватывающий прямоугольник трёх вершин внутри viewport,
 * пересечь с заданным scissor. Правая/нижняя границы исключены. */
static FVM_GraphicsRect bounds(const ScreenVertex *v, const FVM_GraphicsPipelineState *state)
{
    FVM_GraphicsRect result;
    const FVM_GraphicsRect *clip = state->scissor_enabled ? &state->scissor : &state->viewport;
    double min_x = v[0].x;
    double min_y = v[0].y;
    double max_x = v[0].x;
    double max_y = v[0].y;
    unsigned int i;
    unsigned int right;
    unsigned int bottom;
    for (i = 1; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        if (v[i].x < min_x)
        {
            min_x = v[i].x;
        }
        if (v[i].x > max_x)
        {
            max_x = v[i].x;
        }
        if (v[i].y < min_y)
        {
            min_y = v[i].y;
        }
        if (v[i].y > max_y)
        {
            max_y = v[i].y;
        }
    }
    result.x = (unsigned int)floor(min_x);
    result.y = (unsigned int)floor(min_y);
    right = (unsigned int)ceil(max_x);
    bottom = (unsigned int)ceil(max_y);
    if (result.x < clip->x)
    {
        result.x = clip->x;
    }
    if (result.y < clip->y)
    {
        result.y = clip->y;
    }
    if (right > clip->x + clip->width)
    {
        right = clip->x + clip->width;
    }
    if (bottom > clip->y + clip->height)
    {
        bottom = clip->y + clip->height;
    }
    result.width = right > result.x ? right - result.x : 0U;
    result.height = bottom > result.y ? bottom - result.y : 0U;
    return result;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_raster(FvmDrawTarget *target,
    const FvmDrawVertex *a, const FvmDrawVertex *b, const FvmDrawVertex *c)
{
    ScreenVertex v[FVM_DRAW_TRIANGLE_VERTICES];
    FVM_GraphicsRect rect;
    unsigned long samples;
    unsigned int x;
    unsigned int y;
    double area;
    const FVM_GraphicsStencilFaceState *face;
    if (!project(a, &target->state.viewport, v) ||
        !project(b, &target->state.viewport, v + 1) ||
        !project(c, &target->state.viewport, v + 2))
    {
        return FVM_UNSUPPORTED;
    }
    area = edge(v, v + 1, v[2].x, v[2].y);
    if (area == 0.0 || target->state.cull == FVM_GRAPHICS_CULL_FRONT_AND_BACK ||
        (area > 0.0 && target->state.cull == FVM_GRAPHICS_CULL_FRONT) ||
        (area < 0.0 && target->state.cull == FVM_GRAPHICS_CULL_BACK))
    {
        return FVM_OK;
    }
    face = area > 0.0 ? &target->stencil.front : &target->stencil.back;
    if (area < 0.0)
    {
        ScreenVertex swap = v[1];
        v[1] = v[2];
        v[2] = swap;
    }
    rect = bounds(v, &target->state);
    samples = (unsigned long)rect.width * rect.height * target->sample_count;
    if (samples > target->samples_left)
    {
        return FVM_UNSUPPORTED;
    }
    target->samples_left -= samples;
    for (y = rect.y; y < rect.y + rect.height; ++y)
    {
        /* EN: Budget/cancellation check before each row, even uncovered pixels.
         * RU: Проверить бюджет/остановку перед строкой, даже для пустых пикселей. */
        if (target->work && rect.width)
        {
            const FVM_Result result = target->work(target->work_state, (size_t)rect.width * target->sample_count);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        for (x = rect.x; x < rect.x + rect.width; ++x)
        {
            unsigned int s;
            const size_t base = ((size_t)y * target->width + x) * target->sample_count;
            for (s = 0; s < target->sample_count; ++s)
            {
                double e[3];
                double px;
                double py;
                fvm_graphics_multisample_offset(target->sample_count, s, &px, &py);
                px += x;
                py += y;
                e[0] = edge(v + 1, v + 2, px, py);
                e[1] = edge(v + 2, v, px, py);
                e[2] = edge(v, v + 1, px, py);
                if (covered(e[0], v + 1, v + 2) && covered(e[1], v + 2, v) &&
                    covered(e[2], v, v + 1))
                {
                    FVM_Result result = fragment(target, v, e, base + s, face);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                }
            }
        }
    }
    return FVM_OK;
}
