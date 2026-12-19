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

/* EN: Capture the visible scale readout without inspecting its AS owner.
 * RU: Скопировать видимый индикатор масштаба без доступа к владельцу AS. */
static int workspace_scale_sample(SDL_Renderer *renderer, unsigned char *pixels)
{
    const SDL_Rect region = {945, 304, 50, 24};
    return SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 50 * 3) == 0;
}

/* EN: Sketch a frame, reset the camera and dock and restore open windows.
 * RU: Задать рамку, нормализовать камеру, свернуть и вернуть открытые окна. */
static void advance_workspace_shelf(SDL_Renderer *renderer)
{
    static unsigned int initial;
    static int initial_center;
    static int cancellation;
    static int grid;
    static unsigned char scale_sample[50 * 24 * 3];
    unsigned char sample[sizeof(scale_sample)];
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
        if (grid == 0)
        {
            if (pixel(renderer, 947, 280) != 0x30445b || pixel(renderer, 989, 280) != 0x30445b ||
                pixel(renderer, 969, 280) != 0x202e40 || !workspace_scale_sample(renderer, scale_sample))
            {
                return;
            }
            click(983, 285);
            grid = 1;
            return;
        }
        if (grid == 1)
        {
            if (area <= initial || !workspace_scale_sample(renderer, sample) ||
                memcmp(sample, scale_sample, sizeof(sample)) == 0)
            {
                return;
            }
            click(956, 285);
            grid = 2;
            return;
        }
        if (area != initial || !workspace_scale_sample(renderer, sample) ||
            memcmp(sample, scale_sample, sizeof(sample)) != 0)
        {
            return;
        }
        puts("PASS workspace shelf displayed two zoom controls in one row and a live readout");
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
