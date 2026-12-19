/* Copyright (c) 2026 bhgv
 * EN: Drive an AS3 shelf reorder without changing the open documents or focus.
 * RU: Переставить карточки AS3 с сохранением открытых документов и фокуса.
 */


/* EN: Inspect held, cancelled and acknowledged shelf positions on a live SDL display.
 * RU: Сверить удерживаемую, отменённую и подтверждённую перестановку на экране SDL. */
static int reorder_shelf(SDL_Renderer *renderer, int title_x, int title_y)
{
    enum { First = 160, Second = 191, CardX = 25 };
    static int phase; /* Number of admitted shelf transitions. */
    const unsigned int active = 0x336d73;
    const unsigned int first = pixel(renderer, 13, First);
    const unsigned int second = pixel(renderer, 13, Second);
    const unsigned int menu = pixel(renderer, 225, 58);
    if (pixel(renderer, title_x, title_y) != 0x4b657d && menu != 0x293d53)
    {
        return 0;
    }
    switch (phase)
    {
    case 0:
        if (first != active || second == active)
        {
            return 0;
        }
        hold_drag(CardX, First, CardX, Second);
        break;
    case 1:
        if (first == active || second != active)
        {
            return 0;
        }
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 2:
        if (first != active || second == active)
        {
            return 0;
        }
        release_drag(CardX, Second);
        drag(CardX, First, 0, Second - First);
        break;
    case 3:
        if (second != active)
        {
            return 0;
        }
        click(25, 61);
        break;
    case 4:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b || second != active || first == active)
        {
            return 0;
        }
        click(25, 61);
        break;
    case 5:
        if (menu == 0x293d53)
        {
            return 0;
        }
        drag(CardX, Second, 0, First - Second);
        break;
    case 6:
        if (first != active)
        {
            return 0;
        }
        click(25, 61);
        break;
    case 7:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b || first != active || second == active)
        {
            return 0;
        }
        click(25, 61);
        break;
    default:
        if (menu == 0x293d53)
        {
            return 0;
        }
        puts("PASS AS3 previewed, cancelled and confirmed shelf reordering without changing focus");
        return 1;
    }
    ++phase;
    return 0;
}
