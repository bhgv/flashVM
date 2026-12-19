/* Copyright (c) 2026 bhgv
 * EN: Verify that the attached task selector preserves independent stop ownership.
 * RU: Проверить, что выбор подключённых задач сохраняет отдельные остановки.
 */
static uint32_t worker_stamp;   /* Retained stop before switching back to the timeline. */


/* EN: Detect the task count beyond the unadorned running timeline label.
 * RU: Найти счётчик задач справа от обычной надписи работающего таймлайна. */
static int task_list_visible(SDL_Renderer *renderer)
{
    const SDL_Rect region = {810, 8, 151, 22};
    unsigned char pixels[151 * 22 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 151 * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        if (pixels[byte] > 170)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Drive each native target transition only after the previous visible acknowledgement.
 * RU: Перейти к следующей команде цели после видимого подтверждения предыдущей. */
static void advance_tasks(SDL_Renderer *renderer)
{
    const uint32_t running = status_stamp(renderer, 0x335144);
    switch (stage)
    {
    case 0:
        if (pixel(renderer, 13, 94) != 0x30445b) { return; }
        click(25, 94);
        break;
    case 1:
        if (pixel(renderer, 85, 302) != 0x30445b) { return; }
        click(110, 302);
        break;
    case 2:
        if (!running) { return; }
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    case 3:
        if (!running || !task_list_visible(renderer)) { return; }
        inspector_action(7, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL);
        break;
    case 4:
        if (!status_stamp(renderer, 0x344c61)) { return; }
        puts("PASS AS3 selected an attached FlashVM worker");
        inspector_action(2, SDLK_F6, SDL_SCANCODE_F6, KMOD_NONE);
        break;
    case 5:
        worker_stamp = stopped(renderer);
        if (!worker_stamp) { return; }
        inspector_action(8, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 6:
        if (!running || !task_list_visible(renderer)) { return; }
        puts("PASS AS3 selected the running timeline while the attached worker remained stopped");
        inspector_action(7, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL);
        break;
    case 7:
        if (stopped(renderer) != worker_stamp) { return; }
        inspector_action(5, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 8:
        if (running || stopped(renderer)) { return; }
        puts("PASS AS3 recovered the attached worker stop and detached");
        click(25, 61);
        break;
    case 9:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++stage;
}
