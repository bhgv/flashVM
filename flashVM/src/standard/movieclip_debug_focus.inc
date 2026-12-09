/* Copyright (c) 2026 bhgv
 * EN: Capture the independent coordinate space of a debugger-selected clip.
 * RU: Записать отдельную систему координат клипа, выбранного в отладчике.
 */


/* EN: Restore the lookup policy on all focus-capture exits.
 * RU: Восстановить режим чтения свойств при любом выходе из записи клипа. */
struct FocusVisualRead
{
    bool &active; /* Borrowed owner-thread flag. */
    bool previous;

    /* EN/RU: Set and restore / установить и восстановить. */
    explicit FocusVisualRead(bool &flag) : active(flag), previous(flag) { active = true; }
    ~FocusVisualRead() { active = previous; }
};


/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
FVM_Result fvm_movie_raster_capture_focus(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_Affine &stage, FVM_MovieRaster **out)
{
    FocusVisualRead lookup(c->crash.visual_read);
    FVM_NativeCallGuard guard(c);
    FVM_Affine ancestor = identity();
    FVM_Affine inverse = *view;
    if (!invert(inverse))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *owner = parent(clip);
    const FVM_Result result = owner ? matrix(c, owner, ancestor) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    stage = multiply(multiply(*view, ancestor), inverse);
    return capture_raster(c, clip, view, width, height, background, out, true, true);
}
