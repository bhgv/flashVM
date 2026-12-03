/* Copyright (c) 2026 bhgv
 * EN: Observe adjacent exposures and ordinary editing on the SDL surface.
 * RU: Проверить соседние экспозиции и обычные правки на поверхности SDL.
 */

enum OnionTestStep {
    ONION_OPEN,     /* Open the timeline in the startup palette. */
    ONION_FRAME,    /* Select the middle exposure on the Actor row. */
    ONION_SWITCH,   /* Turn the drawing aid on from its initial off state. */
    ONION_SHOWN,    /* Check vector and bitmap ghosts over the opaque background. */
    ONION_HIDDEN,   /* Wait for the button to clear both overlays. */
    ONION_REOPENED, /* Confirm the button restores the overlays on the same frame. */
    ONION_SELECT,   /* Check that Obj can select the current frame. */
    ONION_PICK,     /* Click a ghost and verify that the selection clears. */
    ONION_ZOOMED,   /* Check the same ghosts at their zoomed positions. */
    ONION_RESET,    /* Restore the camera before playback. */
    ONION_PLAY,     /* Check that the ghosts disappear during playback. */
    ONION_RESUME,   /* Verify restored ghosts when editing resumes. */
    ONION_DONE      /* Let the observer export from a new editing frame. */
};

static enum OnionTestStep onion_step; /* Visible checkpoint of the native test. */

#define ONION_BACKDROP 0xf0f0f0 /* Static opaque paint beneath both ghosts. */
#define ONION_ACTOR 0x229955    /* Current solid path in frame two. */
#define ONION_WARM 0xd24b5a     /* Previous-frame marker on the ruler. */
#define ONION_COOL 0x317ece     /* Next-frame marker on the ruler. */


/* EN: Recognize the red tint on the neutral backdrop without depending on
 * rounding one color channel in the rasterizer.
 * RU: Найти красный оттенок на нейтральном фоне независимо от округления канала. */
static int onion_warm(unsigned pixel)
{
    const unsigned red = pixel >> 16;
    const unsigned green = (pixel >> 8) & 255U;
    return red > green + 25U;
}


/* EN: Recognize the blue tint on the neutral backdrop.
 * RU: Найти синий оттенок на нейтральном фоне. */
static int onion_cool(unsigned pixel)
{
    const unsigned red = pixel >> 16;
    const unsigned blue = pixel & 255U;
    return blue > red + 25U;
}


/* EN: Read the production grid at 960×640 and advance the native workflow.
 * RU: Считать штатную сетку в окне 960×640 и продолжить нативный сценарий. */
static void inspect_scene_onion(SDL_Renderer *renderer)
{
    if (!scene_visible || !getenv("FVM_PAIRED_TEST_SCENE_ONION") || onion_step == ONION_DONE)
    {
        return;
    }
    const unsigned before = ink_pixel(renderer, 195, 164);
    const unsigned after = ink_pixel(renderer, 367, 164);
    const unsigned current = ink_pixel(renderer, 282, 164);
    const unsigned object_id = ink_pixel(renderer, 462, 241);
    const unsigned warm_mark = ink_pixel(renderer, 581, 121);
    const unsigned cool_mark = ink_pixel(renderer, 626, 121);
    switch (onion_step)
    {
    case ONION_OPEN:
        onion_step = ONION_FRAME;
        click(630, 109);
        break;
    case ONION_FRAME:
        if (ink_pixel(renderer, 660, 114) == 0xffca6d && before == 0xe04444)
        {
            onion_step = ONION_SWITCH;
            click(607, 166);
        }
        break;
    case ONION_SWITCH:
        if (before == ONION_BACKDROP && current == ONION_ACTOR && after == ONION_BACKDROP)
        {
            onion_step = ONION_SHOWN;
            click(782, 225);
        }
        break;
    case ONION_SHOWN:
        if (onion_warm(before) && onion_cool(after) && current == ONION_ACTOR &&
            warm_mark == ONION_WARM && cool_mark == ONION_COOL &&
            ink_pixel(renderer, 345, 164) == ONION_BACKDROP && ink_pixel(renderer, 315, 215) == ONION_BACKDROP)
        {
            onion_step = ONION_HIDDEN;
            click(782, 225);
            puts("PASS SDL showed tinted vector and nested bitmap exposures with transparent edges");
        }
        break;
    case ONION_HIDDEN:
        if (before == ONION_BACKDROP && current == ONION_ACTOR && after == ONION_BACKDROP &&
            warm_mark != ONION_WARM && cool_mark != ONION_COOL)
        {
            onion_step = ONION_REOPENED;
            click(782, 225);
        }
        break;
    case ONION_REOPENED:
        if (onion_warm(before) && onion_cool(after) && current == ONION_ACTOR)
        {
            onion_step = ONION_SELECT;
            key(SDL_KEYDOWN, SDLK_v, KMOD_NONE);
            key(SDL_KEYUP, SDLK_v, KMOD_NONE);
            click(282, 164);
        }
        break;
    case ONION_SELECT:
        if (object_id == 0xe0e8e4)
        {
            onion_step = ONION_PICK;
            click(195, 164);
        }
        break;
    case ONION_PICK:
        if (object_id != 0xe0e8e4 && onion_warm(before))
        {
            onion_step = ONION_ZOOMED;
            click(403, 82);
            vector_wheel(282, 190);
            puts("PASS SDL selected current artwork and passed through adjacent artwork");
        }
        break;
    case ONION_ZOOMED:
        if (onion_warm(ink_pixel(renderer, 170, 164)) && onion_cool(ink_pixel(renderer, 385, 164)))
        {
            onion_step = ONION_RESET;
            click(425, 82);
            puts("PASS SDL kept both onion exposures aligned with the zoomed page");
        }
        break;
    case ONION_RESET:
        if (onion_warm(before) && onion_cool(after) && ink_pixel(renderer, 170, 164) == ONION_BACKDROP)
        {
            onion_step = ONION_PLAY;
            click(511, 207);
            puts("PASS SDL removed the zoomed raster when restoring the camera");
        }
        break;
    case ONION_PLAY:
        if (warm_mark != ONION_WARM && cool_mark != ONION_COOL && !onion_cool(after))
        {
            onion_step = ONION_RESUME;
            click(607, 166);
        }
        break;
    case ONION_RESUME:
        if (warm_mark == ONION_WARM && cool_mark == ONION_COOL && onion_warm(before) && onion_cool(after))
        {
            onion_step = ONION_DONE;
            click(630, 125);
            puts("PASS SDL suspended onion skin during playback and restored it for editing");
        }
        break;
    case ONION_DONE:
        break;
    }
}
