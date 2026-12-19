/* Copyright (c) 2026 bhgv
 * EN: Select two anchors through native input and save the converted segment.
 * RU: Выделить две вершины штатным вводом и сохранить преобразованный сегмент.
 */


/* EN: Locate the two anchors at the top corners of the fixture's single solid shape.
 * RU: Найти две вершины на верхних углах единственной сплошной фигуры. */
static int node_anchors(SDL_Renderer *renderer, int *left, int *right, int *top)
{
    enum { Width = 830, Height = 470, Row = Width * 3 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Height * Row]; /* Color readback on the renderer owner. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Row) != 0)
    {
        return 0;
    }
    for (int y = 0; y < Height; ++y)
    {
        int first = Width;
        int last = -1;
        for (int x = 0; x < Width; ++x)
        {
            const unsigned char *color = pixels + y * Row + 3 * x;
            if (color[0] == 0xe1 && color[1] == 0x84 && color[2] == 0x37)
            {
                if (first == Width)
                {
                    first = x;
                }
                last = x;
            }
        }
        if (last - first > 100)
        {
            *left = region.x + first;
            *right = region.x + last + 1;
            *top = region.y + y;
            return 1;
        }
    }
    return 0;
}


/* EN: Capture the corner handle so a replay waits for the selected radius.
 * RU: Снять пиксели вершины, чтобы дождаться увеличения её рамки после выделения. */
static int node_handle(SDL_Renderer *renderer, int x, int y, unsigned char *pixels)
{
    const SDL_Rect region = {x - 5, y - 5, 11, 11};
    return SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 33) == 0;
}


/* EN: Confirm the save completed before asking the desktop to quit.
 * RU: Дождаться сохранения перед выходом из рабочего стола. */
static int converted_saved(void)
{
    char content[512];
    FILE *file = fopen("Nodes.svg", "r");
    if (!file)
    {
        return 0;
    }
    const size_t count = fread(content, 1, sizeof(content) - 1, file);
    content[count] = 0;
    fclose(file);
    return strstr(content, " C ") != NULL;
}


#include "paired-sdl-as3-svg-geometry.inc"

/* EN: Retain the first anchor while toggling the second, then convert and save normally.
 * RU: Сохранить первое выделение при добавлении второй вершины, затем преобразовать и сохранить. */
static void advance_nodes(SDL_Renderer *renderer)
{
    static int left, right, top; /* Corner positions recovered from the original raster. */
    static int tools_x, tools_y; /* Coordinates of the upper right-gutter tool. */
    static unsigned char previous[11 * 11 * 3]; /* Corners before selection. */
    unsigned char current[11 * 11 * 3];
    switch (step)
    {
    case 0:
        if (!node_anchors(renderer, &left, &right, &top) ||
            !figure_tool(renderer, 0x324b61, 0x324b61, &tools_x, &tools_y))
        {
            return;
        }
        click(tools_x, tools_y + 96);
        break;
    case 1:
        if (pixel(renderer, tools_x, tools_y + 96) != 0x366e74)
        {
            return;
        }
        click((left + right) / 2, top + 2);
        break;
    case 2:
        if (!overlay_visible(renderer, left, top) || !node_handle(renderer, left, top, previous))
        {
            return;
        }
        click(left, top);
        break;
    case 3:
        if (!node_handle(renderer, left, top, current) ||
            memcmp(previous, current, sizeof(current)) == 0 ||
            !node_handle(renderer, right, top, previous))
        {
            return;
        }
        SDL_Event ctrl = {0};
        ctrl.type = SDL_KEYDOWN;
        ctrl.key.keysym.sym = SDLK_LCTRL;
        ctrl.key.keysym.scancode = SDL_SCANCODE_LCTRL;
        ctrl.key.keysym.mod = KMOD_LCTRL;
        ctrl.key.state = SDL_PRESSED;
        post(&ctrl);
        click(right, top);
        ctrl.type = SDL_KEYUP;
        ctrl.key.keysym.mod = KMOD_NONE;
        ctrl.key.state = SDL_RELEASED;
        post(&ctrl);
        break;
    case 4:
        if (!node_handle(renderer, right, top, current) ||
            memcmp(previous, current, sizeof(current)) == 0)
        {
            return;
        }
        if (!node_handle(renderer, left + (right - left) / 3, top, previous))
        {
            return;
        }
        click(tools_x - 8, tools_y + 159 + 3 * 18);
        break;
    case 5:
        if (!node_handle(renderer, left + (right - left) / 3, top, current) ||
            memcmp(previous, current, sizeof(current)) == 0)
        {
            return;
        }
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 6:
        if (!converted_saved())
        {
            return;
        }
        puts("PASS AS3 converted the span between two selected anchors");
        click(25, 61);
        break;
    case 7:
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
