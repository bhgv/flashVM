/* Copyright (c) 2026 bhgv
 * EN: Drive pane-local guides and the AS3 geometry worker through the visible XML shelf.
 * RU: Проверить направляющие окна и поток геометрии AS3 через видимую XML-полку.
 */


/* EN: Wait for an actual canonical save, independently of repaint or focus.
 * RU: Дождаться канонического файла независимо от смены фокуса и отрисовки. */
static int geometry_saved(void)
{
    FILE *file = fopen("Paths.svg", "r");
    char bytes[256];
    if (!file)
    {
        return 0;
    }
    const size_t count = fread(bytes, 1, sizeof(bytes) - 1, file);
    bytes[count] = 0;
    fclose(file);
    return strstr(bytes, "viewBox=") != NULL;
}


/* EN: Select the backmost fill, create a guide, submit an operation and save.
 * RU: Выделить заднюю заливку, создать направляющую, выполнить операцию и сохранить. */
static void advance_geometry(SDL_Renderer *renderer)
{
    static int left, right, top; /* EN/RU: Visible bounds / видимые границы. */
    static int tx, ty; /* EN/RU: Figure tools / инструменты фигур. */
    static unsigned char hint[200 * 21 * 3]; /* EN/RU: Initial dialog hint / подсказка диалога. */
    unsigned char note[sizeof(hint)];
    static int refused; /* EN/RU: Invalid edit submitted / отправлена неверная правка. */
    static Uint32 preview; /* EN/RU: Local outline / локальная обводка. */
    static Uint32 guide; /* EN/RU: First visible guide / первое отображение направляющей. */
    static Uint32 start; /* EN/RU: Gesture injection time / момент ввода. */
    const int row = atoi(getenv("FVM_AS3_GEOMETRY"));
    static int clicks; /* EN/RU: Repeated operand selection / повторный выбор заливки. */
    const int modal = pixel(renderer, row % 4 ? 910 : 660, 283) == 0x293d53;
    switch (step)
    {
    case 0:
        if (!node_anchors(renderer, &left, &right, &top) ||
            !figure_tool(renderer, 0x324b61, 0x324b61, &tx, &ty))
        {
            return;
        }
        click(tx - 13, ty + 96);
        break;
    case 1:
        if (pixel(renderer, tx - 13, ty + 96) != 0x366e74)
        {
            return;
        }
        click(left + 15, top + 14);
        break;
    case 2:
        if (!overlay_visible(renderer, left, top))
        {
            return;
        }
        click(961, 254);
        break;
    case 3:
        if (pixel(renderer, 668, 242) != 0x293d53)
        {
            return;
        }
        click(706, 286);
        break;
    case 4:
        if (pixel(renderer, 668, 242) == 0x293d53)
        {
            return;
        }
        start = SDL_GetTicks();
        click(left + 36, top + 26);
        break;
    case 5:
        if (fill_area(renderer, 0x10a9bf) < 70)
        {
            return;
        }
        guide = SDL_GetTicks() - start;
        click(961, 221);
        break;
    case 6:
        if (pixel(renderer, 668, 210) != 0x293d53)
        {
            return;
        }
        click(782, 225 + (row % 4) * 32);
        break;
    case 7:
        if (!modal)
        {
            return;
        }
        if (row == 4 && !refused)
        {
            if (!appearance_note(renderer, hint))
            {
                return;
            }
            submit_path("80,70,0,220", 1);
            refused = 1;
            return;
        }
        if (row == 4 && (!appearance_note(renderer, note) || memcmp(note, hint, sizeof(note)) == 0))
        {
            return;
        }
        start = SDL_GetTicks();
        if (row % 4 && row != 5)
        {
            if (clicks < 3)
            {
                if ((clicks == 1 && fill_area(renderer, 0xd42d98) < 70) ||
                    (clicks == 2 && fill_area(renderer, 0xd42d98) != 0))
                {
                    return;
                }
                click(right + 12, top + 50 + 10 * clicks);
                ++clicks;
                return;
            }
            if (fill_area(renderer, 0xd42d98) < 70)
            {
                return;
            }
            click(540, 264);
        }
        else
        {
            if (row == 5)
            {
                click(560, 194);
                select_all();
                type_text("2");
                click(540, 264);
            }
            else
            {
                submit_path("80,70,410,220", 1);
            }
        }
        break;
    case 8:
        if (modal && !preview && fill_area(renderer, 0xda2c8e) > 70)
        {
            preview = SDL_GetTicks() - start;
        }
        if (modal || !has_fill(renderer, 0xe18437) ||
            (row % 4 == 0 && pixel(renderer, left + 10, top - 8) != 0xe18437) ||
            (row % 4 != 0 && has_fill(renderer, 0x19bd85)))
        {
            return;
        }
        FILE *timing = fopen("geometry-ms.txt", "w");
        if (timing)
        {
            fprintf(timing, "%u %u %u\n", guide, SDL_GetTicks() - start, preview);
            fclose(timing);
        }
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 9:
        if (!geometry_saved())
        {
            return;
        }
        click(25, 61);
        break;
    case 10:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    printf("geometry stage %d\n", step);
    fflush(stdout);
    ++step;
}
