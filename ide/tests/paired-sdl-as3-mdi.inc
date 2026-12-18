/* Copyright (c) 2026 bhgv
 * EN: Check committed MDI root geometry, selection and detachment.
 * RU: Проверять подтверждённую геометрию MDI, выбор вкладки и её отделение.
 */


/* EN: Retain probe points across native presentation callbacks.
 * RU: Сохранять точки проверки между вызовами отрисовки. */
typedef struct MdiReplay
{
    int step; /* Current MDI action. */
    int x; /* Title sample x before moving. */
    int y; /* Title sample y before moving. */
    int grip_x; /* Grip sample x before resizing. */
    int grip_y; /* Grip sample y before resizing. */
    int tab_x; /* Selected tab sample x. */
    int tab_y; /* Selected tab sample y. */
} MdiReplay;


/* EN: Move and resize the group before selecting its other tab. Return one once selection is queued.
 * RU: Переместить и изменить размер группы. Вернуть единицу после отправки выбора вкладки. */
static int move_mdi(SDL_Renderer *renderer, unsigned int menu, MdiReplay *group)
{
    int x, y;

    if (group->step == 0)
    {
        if (!tab_point(renderer, 0x52788c, &x, &y) ||
            !tab_point(renderer, 0x344c61, &group->tab_x, &group->tab_y))
        {
            return 0;
        }
        chord(SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_NONE);
        wheel(1);
        click(25, 61);
        group->step++;
        return 0;
    }
    /* A visible enabled command confirms that the last geometry reply was consumed. */
    if (group->step % 2 == 1)
    {
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b)
        {
            return 0;
        }
        click(25, 61);
        group->step++;
        return 0;
    }
    if (menu == 0x293d53)
    {
        return 0;
    }
    if (group->step == 2)
    {
        if (!title(renderer, 0x314758, &group->x, &group->y))
        {
            return 0;
        }
        drag(group->x, group->y, 16, 36);
        click(25, 61);
        group->step++;
        return 0;
    }
    if (pixel(renderer, group->x + 16, group->y + 36) != 0x314758 ||
        pixel(renderer, group->x, group->y) == 0x314758)
    {
        return 0;
    }
    if (group->step == 4)
    {
        if (!resize_grip(renderer, &group->grip_x, &group->grip_y))
        {
            return 0;
        }
        drag(group->grip_x, group->grip_y, 20, 16);
        click(25, 61);
        group->step++;
        return 0;
    }
    if (pixel(renderer, group->grip_x + 20, group->grip_y + 16) != 0x7394af ||
        pixel(renderer, group->grip_x, group->grip_y) == 0x7394af ||
        !tab_point(renderer, 0x344c61, &group->tab_x, &group->tab_y))
    {
        return 0;
    }
    click(group->tab_x, group->tab_y);
    return 1;
}


/* EN: Verify maximization and restoration, then detach the active document.
 * RU: Проверить разворот и возврат размера, затем отделить активный документ. */
static int detach_mdi(SDL_Renderer *renderer, MdiReplay *group)
{
    int x, y;

    if (group->step == 7)
    {
        if (!title(renderer, 0x314758, &x, &y) || y > 60 ||
            pixel(renderer, group->grip_x + 20, group->grip_y + 16) == 0x7394af)
        {
            return 0;
        }
        for (x = 939; x >= 850; --x)
        {
            if (pixel(renderer, x, y) == 0x314758)
            {
                break;
            }
        }
        if (x < 850)
        {
            return 0;
        }
        click(x - 9, y);
        group->step++;
        return 0;
    }
    if (pixel(renderer, group->tab_x, group->tab_y) != 0x52788c ||
        !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return 0; }
    if (pixel(renderer, group->grip_x + 20, group->grip_y + 16) != 0x7394af ||
        pixel(renderer, group->x + 16, group->y + 36) != 0x314758)
    {
        return 0;
    }
    if (group->step == 6)
    {
        puts("PASS AS3 moved and resized the MDI container through Limbo");
        puts("PASS AS3 switched between two documents in one Limbo MDI group");
        click(group->grip_x + 19, group->y + 36);
        group->step++;
        return 0;
    }
    puts("PASS AS3 maximized and restored the MDI group without changing the selected tab");
    click(x + 24, y + 23);
    chord(SDLK_d, SDL_SCANCODE_D, KMOD_CTRL);
    return 1;
}
