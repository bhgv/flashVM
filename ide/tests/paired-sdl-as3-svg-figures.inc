/* Copyright (c) 2026 bhgv
 * EN: Drive rectangle and ellipse authoring in the real SVG owner.
 * RU: Проверить создание прямоугольника и эллипса у штатного владельца SVG.
 */
#include <sys/stat.h>

enum { FigureWidth = 110, FigureHeight = 52 }; /* Screen extent of the native drag. */


/* EN: Hold a pointer after moving it to the second point and let SDL present its preview.
 * RU: Удержать указатель после движения ко второй точке и дать SDL показать предпросмотр. */
static void figure_hover_drag(int x, int y, int dx, int dy)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = x + dx;
    event.motion.y = y + dy;
    post(&event);
}


/* EN: Release a held SVG gesture at the selected point.
 * RU: Отпустить удерживаемый жест SVG в выбранной точке. */
static void figure_release(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
}


/* EN: Complete a figure with a press, movement and release through SDL.
 * RU: Завершить фигуру нажатием, движением и отпусканием через SDL. */
static void figure_drag(int x, int y, int dx, int dy)
{
    figure_hover_drag(x, y, dx, dy);
    figure_release(x + dx, y + dy);
}


/* EN: Identify the violet edit preview without counting the committed blue overlay.
 * RU: Распознать фиолетовый предпросмотр, исключив подтверждённую синюю обводку. */
static int edit_preview_visible(SDL_Renderer *renderer, int x, int y)
{
    const SDL_Rect region = {x - 3, y - 3, 7, 7};
    unsigned char pixels[7 * 7 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 7 * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        if (pixels[byte] > pixels[byte + 1] + 10 && pixels[byte + 2] > pixels[byte] + 14)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Sample a narrow section of a proposed line segment, away from the earlier figures.
 * RU: Сверить узкий участок предполагаемого отрезка вдали от других фигур. */
static int line_visible(SDL_Renderer *renderer, int x, int y)
{
    for (int dy = -4; dy <= 4; ++dy)
    {
        unsigned int color = pixel(renderer, x, y + dy);
        unsigned int red = color >> 16;
        unsigned int green = (color >> 8) & 255;
        unsigned int blue = color & 255;
        if (blue > red + 14 && blue > green + 14)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Distinguish the cyan selection overlay from the default blue outline near a given point.
 * RU: Отличить бирюзовый контур выделения от синего штриха около заданной точки. */
static int overlay_visible(SDL_Renderer *renderer, int x, int y)
{
    const SDL_Rect region = {x - 3, y - 3, 7, 7};
    unsigned char pixels[7 * 7 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 7 * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        const int red = pixels[byte];
        const int green = pixels[byte + 1];
        const int blue = pixels[byte + 2];
        if (blue > green && green > red + 14 && green - red > blue - green)
        {
            return 1;
        }
    }
    return 0;
}


#include "paired-sdl-as3-svg-transforms.inc"


/* EN: Find enough blue antialiased edge pixels inside the figure's paper region.
 * RU: Проверить площадь сглаженной синей границы на листе в области фигуры. */
static int figure_visible(SDL_Renderer *renderer, int x, int y)
{
    enum { Width = FigureWidth + 6, Height = FigureHeight + 6 };
    const SDL_Rect region = {x - 3, y - 3, Width, Height};
    unsigned char pixels[Width * Height * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    unsigned int blue = 0;
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        if (pixels[byte + 2] > pixels[byte] + 10 && pixels[byte + 2] > pixels[byte + 1] + 15)
        {
            ++blue;
        }
    }
    return blue >= 70;
}


/* EN: Find the two figure controls at the far side of the active pane.
 * RU: Найти кнопки фигур с правого края активного окна. */
static int figure_tool(SDL_Renderer *renderer, unsigned int first, unsigned int second, int *x, int *y)
{
    enum { Width = 830, Height = 470, Row = Width * 3 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Height * Row]; /* Color readback on the renderer owner. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Row) != 0)
    {
        return 0;
    }
    for (int col = Width - 3; col >= 0; --col)
    {
        for (int row = 0; row < Height - 24; ++row)
        {
            const unsigned char *upper = pixels + row * Row + col * 3;
            const unsigned char *lower = upper + 24 * Row;
            unsigned int upper_color = ((unsigned int)upper[0] << 16) | ((unsigned int)upper[1] << 8) | upper[2];
            unsigned int lower_color = ((unsigned int)lower[0] << 16) | ((unsigned int)lower[1] << 8) | lower[2];
            if (upper_color == first && lower_color == second)
            {
                *x = region.x + col - 1;
                *y = region.y + row + 2;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Author two shapes on a blank page and confirm the selected tool between drags.
 * RU: Создать две фигуры на пустом листе и проверить выбранный инструмент перед каждым жестом. */
static void figures(SDL_Renderer *renderer)
{
    static int start_x; /* Screen x of the current figure's first point. */
    static int start_y; /* Screen y of the current figure's first point. */
    static int rect_x; /* Screen x of the rectangle retained during ellipse Undo. */
    static int rect_y; /* Screen y of the rectangle retained during ellipse Undo. */
    static int control_x; /* Right-hand toolbar column selected on open. */
    static int control_y; /* Upper button of the right-hand toolbar. */
    static int fill_requested; /* Fill toggle waiting for its confirmed style. */
    static int moving_outline; /* Preview the committed selection before releasing. */
    static int moving_node; /* Preview the copied anchor before editing it. */
    struct stat saved;
    int x, y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 216) != 0x30445b)
        {
            return;
        }
        click(110, 216);
        break;
    case 2:
        if (!figure_tool(renderer, 0x324b61, 0x324b61, &x, &y))
        {
            return;
        }
        puts("PASS AS3 created a new SVG with the Files menu");
        control_x = x;
        control_y = y;
        click(x, y);
        break;
    case 3:
        if (!figure_tool(renderer, 0x366e74, 0x324b61, &x, &y) || x != control_x ||
            !paper(renderer, &x, &y))
        {
            return;
        }
        puts("PASS AS3 selected Rectangle");
        rect_x = x;
        rect_y = y;
        figure_drag(rect_x, rect_y, FigureWidth, FigureHeight);
        break;
    case 4:
        if (!figure_visible(renderer, rect_x, rect_y) ||
            pixel(renderer, rect_x + FigureWidth / 2, rect_y + FigureHeight / 2) != 0xffffff ||
            !figure_tool(renderer, 0x366e74, 0x324b61, &x, &y) || x != control_x)
        {
            return;
        }
        puts("PASS AS3 authored a rectangle through the SVG pane");
        click(x, y + 24);
        break;
    case 5:
        if (!figure_tool(renderer, 0x324b61, 0x366e74, &x, &y) || x != control_x ||
            !paper(renderer, &x, &y))
        {
            return;
        }
        if (!fill_requested)
        {
            click(control_x, control_y + 111);
            fill_requested = 1;
            return;
        }
        if (pixel(renderer, control_x, control_y + 111) != 0x366e74)
        {
            return;
        }
        start_x = x + 135;
        start_y = y;
        figure_drag(start_x, start_y, FigureWidth, FigureHeight);
        break;
    case 6:
        if (pixel(renderer, start_x + FigureWidth / 2, start_y + FigureHeight / 2) != 0x245ac4)
        {
            return;
        }
        puts("PASS AS3 authored an ellipse through the SVG pane");
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 7:
        if (figure_visible(renderer, start_x, start_y) || !figure_visible(renderer, rect_x, rect_y))
        {
            return;
        }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 8:
        if (pixel(renderer, start_x + FigureWidth / 2, start_y + FigureHeight / 2) != 0x245ac4)
        {
            return;
        }
        if (fill_requested)
        {
            click(control_x, control_y + 111);
            fill_requested = 0;
            return;
        }
        if (pixel(renderer, control_x, control_y + 111) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 undid and restored the ellipse independently of the rectangle");
        puts("PASS AS3 confirmed and cleared the native closed-figure fill");
        click(control_x, control_y + 48);
        break;
    case 9:
        if (pixel(renderer, control_x, control_y + 48) != 0x366e74)
        {
            return;
        }
        figure_drag(rect_x, rect_y + 85, 68, 22);
        break;
    case 10:
        if (pixel(renderer, control_x, control_y + 72) != 0x324b61 ||
            !line_visible(renderer, rect_x + 34, rect_y + 96))
        {
            return;
        }
        figure_drag(rect_x + 115, rect_y + 155, 65, -45);
        break;
    case 11:
        if (!line_visible(renderer, rect_x + 128, rect_y + 108))
        {
            return;
        }
        puts("PASS AS3 continued the line from its previous endpoint");
        click(control_x, control_y + 72);
        break;
    case 12:
        if (pixel(renderer, control_x, control_y + 72) != 0x26374a)
        {
            return;
        }
        figure_drag(rect_x + 15, rect_y + 145, 52, 16);
        break;
    case 13:
        if (!line_visible(renderer, rect_x + 41, rect_y + 153) ||
            pixel(renderer, control_x, control_y + 72) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 finished the polyline and drew a separate line");
        click(control_x - 13, control_y + 96);
        break;
    case 14:
        if (pixel(renderer, control_x - 13, control_y + 96) != 0x366e74)
        {
            return;
        }
        click(rect_x + 45, rect_y);
        break;
    case 15:
        if (!overlay_visible(renderer, rect_x + 45, rect_y))
        {
            return;
        }
        if (!moving_outline)
        {
            figure_hover_drag(rect_x + 45, rect_y, 20, 34);
            moving_outline = 1;
            return;
        }
        if (moving_outline == 2)
        {
            if (edit_preview_visible(renderer, rect_x + 65, rect_y + 34))
            {
                return;
            }
            figure_release(rect_x + 65, rect_y + 34);
            figure_hover_drag(rect_x + 45, rect_y, 20, 34);
            moving_outline = 3;
            return;
        }
        if (!edit_preview_visible(renderer, rect_x + 65, rect_y + 34))
        {
            return;
        }
        if (moving_outline == 1)
        {
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            moving_outline = 2;
            return;
        }
        puts("PASS AS3 previewed and cancelled the outline while the drag was held");
        figure_release(rect_x + 65, rect_y + 34);
        break;
    case 16:
        if (!preview_transforms(renderer, rect_x, rect_y))
        {
            return;
        }
        if (!overlay_visible(renderer, rect_x + 65, rect_y + 34) ||
            edit_preview_visible(renderer, rect_x + 65, rect_y + 34))
        {
            return;
        }
        puts("PASS AS3 selected and moved the rectangle");
        click(control_x, control_y + 96);
        break;
    case 17:
        if (pixel(renderer, control_x, control_y + 96) != 0x366e74 ||
            !overlay_visible(renderer, rect_x + 20, rect_y + 34))
        {
            return;
        }
        if (!moving_node)
        {
            figure_hover_drag(rect_x + 20, rect_y + 34, -12, -12);
            moving_node = 1;
            return;
        }
        if (!edit_preview_visible(renderer, rect_x + 8, rect_y + 22))
        {
            return;
        }
        puts("PASS AS3 previewed the anchor while the node drag was held");
        figure_release(rect_x + 8, rect_y + 22);
        break;
    case 18:
        if (!overlay_visible(renderer, rect_x + 8, rect_y + 22))
        {
            return;
        }
        puts("PASS AS3 moved the selected rectangle node");
        click(control_x - 13, control_y + 135);
        break;
    case 19:
        if (!overlay_visible(renderer, rect_x + 69, rect_y + 27) ||
            pixel(renderer, control_x, control_y + 135) != 0x324b61)
        {
            return;
        }
        click(25, 61);
        break;
    case 20:
        if (pixel(renderer, 85, 61) != 0x30445b || pixel(renderer, 225, 58) != 0x293d53)
        {
            return;
        }
        click(25, 61);
        break;
    case 21:
        if (pixel(renderer, 225, 58) == 0x293d53 || !overlay_visible(renderer, rect_x + 130, rect_y + 34))
        {
            return;
        }
        click(rect_x + 130, rect_y + 34);
        break;
    case 22:
        click(25, 61);
        break;
    case 23:
        if (pixel(renderer, 85, 61) != 0x30445b || pixel(renderer, 225, 58) != 0x293d53)
        {
            return;
        }
        click(25, 61);
        break;
    case 24:
        if (pixel(renderer, 225, 58) == 0x293d53 || pixel(renderer, control_x, control_y + 135) != 0x324b61)
        {
            return;
        }
        click(control_x, control_y + 135);
        break;
    case 25:
        if (line_visible(renderer, rect_x + 130, rect_y + 34))
        {
            return;
        }
        puts("PASS AS3 deleted one selected anchor from the vector contour");
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 26:
        if (!line_visible(renderer, rect_x + 130, rect_y + 34))
        {
            return;
        }
        puts("PASS AS3 restored the deleted anchor with Undo");
        click(25, 61);
        break;
    case 27:
        if (pixel(renderer, 85, 125) != 0x30445b)
        {
            return;
        }
        click(110, 125);
        break;
    case 28:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Фигуры.svg", 1);
        break;
    case 29:
        if (stat("Фигуры.svg", &saved) != 0 || saved.st_size < 320)
        {
            return;
        }
        click(25, 61);
        break;
    case 30:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
