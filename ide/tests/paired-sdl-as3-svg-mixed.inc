/* Copyright (c) 2026 bhgv
 * EN: Drive mixed assets through both authoring profiles.
 * RU: Проверить смешанные ресурсы в обоих профилях редактора.
 */

/* EN: Launch the linked mixed artwork in Test SWF, retire it, then export.
 * RU: Запустить смешанное оформление в Test SWF, закрыть просмотр и экспортировать. */
static void advance_mixed(SDL_Renderer *renderer)
{
    static int exporting; /* Export owns all prompt and quit states. */
    if (exporting)
    {
        advance_scene_export(renderer);
        return;
    }
    const int bitmap = has_fill(renderer, 0x0d92da);
    const int vector = has_fill(renderer, 0xe04444);
    const int as3 = getenv("FVM_PAIRED_TEST_OBJECT_AS3") != NULL;
    switch (step)
    {
    case 0:
        if (!vector || bitmap || pixel(renderer, 442, 120) != 0x324b61)
        {
            return;
        }
        click(410, as3 ? 142 : 120);
        break;
    case 1:
        if (!bitmap || !vector || (as3 && !has_fill(renderer, 0x35cc46)))
        {
            return;
        }
        puts(as3 ? "PASS Test AS3 rendered the placed MovieClip script" :
                   "PASS AS3 played the linked bitmap and vector group in Test SWF");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 2:
        if (bitmap || !vector || pixel(renderer, 442, 120) != 0x324b61)
        {
            return;
        }
        if (as3)
        {
            swatch_chord(313, 120, SDLK_LSHIFT, SDL_SCANCODE_LSHIFT, KMOD_LSHIFT);
        }
        else
        {
            click(313, 120);
        }
        exporting = 1;
        step = 5;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
