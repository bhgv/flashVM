/* Copyright (c) 2026 bhgv
 * EN: Drive mixed assets through both authoring profiles.
 * RU: Проверить смешанные ресурсы в обоих профилях редактора.
 */

/* EN: Launch the linked mixed artwork in Test SWF, retire it, then export.
 * RU: Запустить смешанное оформление в Test SWF, закрыть просмотр и экспортировать. */
static void advance_mixed(SDL_Renderer *renderer)
{
    static int exporting; /* Export owns all prompt and quit states. */
    static int shelf; /* 1 selects Test AS3, 2 selects the SWF 9 export in the reopened menu. */
    static int focus; /* Visit desktop profile and return through the task list. */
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
        if (as3)
        {
            if (focus == 0)
            {
                click(902, 544);
                focus = 1;
                return;
            }
            if (focus == 1)
            {
                if (pixel(renderer, 947, 247) != 0x30445b)
                {
                    return;
                }
                click(960, 158);
                focus = 2;
                return;
            }
            if (focus == 2)
            {
                if (pixel(renderer, 668, 145) != 0x293d53)
                {
                    return;
                }
                click(790, 159);
                focus = 3;
                return;
            }
            if (shelf == 0)
            {
                if (pixel(renderer, 947, 247) != 0x202e40)
                {
                    return;
                }
                puts("PASS right shelf switched from desktop XML back to the selected scene");
                click(962, 94);
                shelf = 1;
                return;
            }
            if (pixel(renderer, 668, 82) != 0x293d53)
            {
                return;
            }
            click(796, 130);
        }
        else
        {
            click(410, 120);
        }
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
            if (shelf != 2)
            {
                click(962, 94);
                shelf = 2;
                return;
            }
            if (pixel(renderer, 668, 82) != 0x293d53)
            {
                return;
            }
            click(796, 194);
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
