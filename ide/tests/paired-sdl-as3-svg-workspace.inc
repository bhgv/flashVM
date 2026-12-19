/* Copyright (c) 2026 bhgv
 * EN: Drive camera and window commands from the real right shelf.
 * RU: Проверить команды камеры и окон на правой полке.
 */

/* EN: Select a View row only after the submenu is visible.
 * RU: Выбирать строку View после появления подменю. */
static int workspace_view_row(SDL_Renderer *renderer, int row)
{
    if (pixel(renderer, 668, 114) != 0x293d53)
    {
        return 0;
    }
    click(797, 130 + row * 32);
    return 1;
}

/* EN: Sketch a frame, reset the camera and dock and restore open windows.
 * RU: Задать рамку, нормализовать камеру, свернуть и вернуть открытые окна. */
static void advance_workspace_shelf(SDL_Renderer *renderer)
{
    static unsigned int initial;
    static int initial_center;
    static int cancellation;
    const unsigned int area = fill_area(renderer, 0xe04444);
    const int center = tween_center(renderer, 0xe04444);
    switch (step)
    {
    case 0:
        if (area < 120 || !center || pixel(renderer, 947, 247) != 0x202e40)
        {
            return;
        }
        initial = area;
        initial_center = center;
        click(905, 544);
        break;
    case 1:
        if (pixel(renderer, 947, 247) != 0x30445b)
        {
            return;
        }
        click(961, 125);
        break;
    case 2:
        if (!workspace_view_row(renderer, 1))
        {
            return;
        }
        break;
    case 3:
        if (pixel(renderer, 668, 114) == 0x293d53)
        {
            if (cancellation == 2 && workspace_view_row(renderer, 1))
            {
                cancellation = 3;
            }
            return;
        }
        if (cancellation == 0)
        {
            if (pixel(renderer, 375, 47) == 0x30445b)
            {
                click(403, 59);
                cancellation = 1;
            }
            return;
        }
        if (cancellation == 1)
        {
            if (pixel(renderer, 375, 47) != 0x30445b && area == initial && center == initial_center)
            {
                click(961, 125);
                cancellation = 2;
            }
            return;
        }
        if (cancellation != 3 || pixel(renderer, 375, 47) != 0x30445b)
        {
            return;
        }
        figure_drag(90, 45, 390, 285);
        break;
    case 4:
        if (area < initial * 2)
        {
            return;
        }
        click(961, 125);
        break;
    case 5:
        if (!workspace_view_row(renderer, 0))
        {
            return;
        }
        break;
    case 6:
        if (area > initial * 3 / 2 || abs(center - initial_center) < 10)
        {
            return;
        }
        click(961, 125);
        break;
    case 7:
        if (!workspace_view_row(renderer, 2))
        {
            return;
        }
        break;
    case 8:
        if (area != initial || center != initial_center)
        {
            return;
        }
        puts("PASS workspace shelf fitted a frame and reset scale and position");
        click(961, 125);
        break;
    case 9:
        if (!workspace_view_row(renderer, 3))
        {
            return;
        }
        break;
    case 10:
        if (area != 0)
        {
            return;
        }
        click(961, 125);
        break;
    case 11:
        if (!workspace_view_row(renderer, 4))
        {
            return;
        }
        break;
    case 12:
        if (area != initial)
        {
            return;
        }
        puts("PASS workspace shelf minimized and restored the open scene");
        click(962, 222);
        break;
    case 13:
        if (pixel(renderer, 947, 247) != 0x30445b)
        {
            return;
        }
        click(962, 255);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
