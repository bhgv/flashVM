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
    const int timeline = pixel(renderer, 650, 51) == 0xffcb71 &&
        pixel(renderer, 742, 103) == 0x324b61;
    switch (step)
    {
    case 0:
        if (!vector || !bitmap)
        {
            return;
        }
        if (as3)
        {
            if (focus == 0)
            {
                click(967, 223);
                focus = 1;
                return;
            }
            if (focus == 1)
            {
                if (pixel(renderer, 955, 294) != 0x252b2e)
                {
                    return;
                }
                click(960, 158);
                focus = 2;
                return;
            }
            if (focus == 2)
            {
                if (pixel(renderer, 938, 157) != 0x252b2e)
                {
                    return;
                }
                click(863, 159);
                focus = 3;
                return;
            }
            if (shelf == 0)
            {
                if (pixel(renderer, 955, 294) == 0x252b2e)
                {
                    return;
                }
                puts("PASS right shelf switched from desktop XML back to the selected scene");
                click(962, 94);
                shelf = 1;
                return;
            }
            if (pixel(renderer, 938, 93) != 0x252b2e)
            {
                return;
            }
            click(870, 125);
        }
        else
        {
            if (pixel(renderer, 555, 51) == 0xffcb71)
            {
                click(620, 43);
                return;
            }
            if (!timeline)
            {
                return;
            }
            click(766, 109);
        }
        break;
    case 1:
        if (!bitmap || !vector || (as3 && !has_fill(renderer, 0x35cc46)) || (!as3 && timeline))
        {
            return;
        }
        puts(as3 ? "PASS Test AS3 rendered the placed MovieClip script" :
                   "PASS AS3 played the linked bitmap and vector group in Test SWF");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 2:
        if (!bitmap || !vector || (!as3 && !timeline))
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
            if (pixel(renderer, 938, 93) != 0x252b2e)
            {
                return;
            }
            click(870, 189);
        }
        else
        {
            click(684, 109);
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
