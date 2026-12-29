/* Copyright (c) 2026 bhgv
 * EN: Common Stage3D depth-first comparison and stencil selection.
 * RU: Общая проверка Stage3D: сначала глубина, затем выбор действия stencil.
 */


/* EN: Compare candidate D24 with the private stored sample, select exactly
 * one S8 action without changing bytes. Return nonzero when both tests pass.
 * RU: Сравнить кандидат D24 с закрытой пробой, выбрать одно действие S8
 * без изменения байтов. Ненулевой результат, когда обе проверки пройдены. */
static int test_fragment_depth(const FvmDrawTarget *target, const FVM_GraphicsStencilFaceState *face,
    const unsigned char *depth_pixel, unsigned long depth, FVM_GraphicsStencilAction *action)
{
    if (target->state.depth_test &&
        !fvm_draw_depth_compare(target->state.compare, depth, fvm_draw_depth_read(depth_pixel)))
    {
        *action = face->depth_fail;
        return 0;
    }
    if (face->compare != FVM_GRAPHICS_COMPARE_ALWAYS &&
        !fvm_draw_stencil_compare(&target->stencil, face->compare, depth_pixel[FVM_DRAW_STENCIL_OFFSET]))
    {
        *action = face->stencil_fail;
        return 0;
    }
    *action = face->both_pass;
    return 1;
}
