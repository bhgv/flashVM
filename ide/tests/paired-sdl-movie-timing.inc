/* Copyright (c) 2026 bhgv
 * EN: Enter movie timing through actual SDL clicks and text input.
 * RU: Ввести темп ролика нативными щелчками и текстовым вводом SDL.
 */

enum MovieTimingStep {
    TIMING_OPEN,         /* Wait for the desktop's floating Scene palette. */
    TIMING_TAB,          /* Wait for the clicked Movie tab. */
    TIMING_RATE,         /* Enter six FPS in the open rate field. */
    TIMING_RATE_APPLIED, /* Open the duration field after the rate was accepted. */
    TIMING_LENGTH,       /* Enter the minimum playback length. */
    TIMING_DONE          /* Let the AS observer validate and save the scene. */
};

static enum MovieTimingStep movie_timing_step; /* Current native input checkpoint. */


/* EN: Advance the native workflow after the corresponding modal is drawn.
 * RU: Продолжить нативный сценарий после отрисовки соответствующего поля. */
static void inspect_scene_movie_timing(SDL_Renderer *renderer)
{
    if (!scene_visible || !getenv("FVM_PAIRED_TEST_MOVIE_TIMING") || movie_timing_step == TIMING_DONE)
    {
        return;
    }
    const int field = ink_pixel(renderer, 425, 150) == 0xe0e8e4;
    switch (movie_timing_step)
    {
    case TIMING_OPEN:
        movie_timing_step = TIMING_TAB;
        click(833, 109);
        break;
    case TIMING_TAB:
        if (ink_pixel(renderer, 850, 109) == 0xffca6d)
        {
            movie_timing_step = TIMING_RATE;
            click(579, 167);
        }
        break;
    case TIMING_RATE:
        if (field)
        {
            movie_timing_step = TIMING_RATE_APPLIED;
            text("6");
            key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
            key(SDL_KEYUP, SDLK_RETURN, KMOD_NONE);
        }
        break;
    case TIMING_RATE_APPLIED:
        if (!field)
        {
            movie_timing_step = TIMING_LENGTH;
            click(777, 167);
        }
        break;
    case TIMING_LENGTH:
        if (field)
        {
            movie_timing_step = TIMING_DONE;
            text("18");
            key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
            key(SDL_KEYUP, SDLK_RETURN, KMOD_NONE);
            puts("PASS SDL entered FPS and minimum frames in Scene Movie");
        }
        break;
    case TIMING_DONE:
        break;
    }
}
