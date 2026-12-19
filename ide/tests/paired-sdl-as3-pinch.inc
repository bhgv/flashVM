/* Copyright (c) 2026 bhgv
 * EN: Drive exact SDL contact sequences through the AS3 desktop stage.
 * RU: Передать точные последовательности контактов SDL через сцену рабочего стола AS3.
 */


/* EN: Post one contact at a logical coordinate in the paired 1000 by 600 stage.
 * RU: Поставить контакт в логической точке парной сцены 1000 на 600. */
static void pinch_finger(Uint32 type, SDL_FingerID identity, int x, int y)
{
    SDL_Event event = {0};
    event.type = type;
    event.tfinger.touchId = 901;
    event.tfinger.fingerId = identity;
    event.tfinger.x = ((float)x + 0.25f) / 1000.0f;
    event.tfinger.y = ((float)y + 0.25f) / 600.0f;
    post(&event);
}


/* EN: Start a provisional one-finger drag and turn it into one confirmed pinch step.
 * RU: Начать пробный сдвиг одним пальцем и превратить его в один подтверждённый шаг масштаба. */
static void pinch(int direction)
{
    const int first = 138;
    const int second = direction > 0 ? 190 : 220;
    const int y = 588;
    pinch_finger(SDL_FINGERDOWN, 1, 100, y);
    pinch_finger(SDL_FINGERMOTION, 1, first, y);
    pinch_finger(SDL_FINGERDOWN, 2, second, y);
    pinch_finger(SDL_FINGERMOTION, 2, second + direction * 18, y);
    pinch_finger(SDL_FINGERMOTION, 2, second + direction * 36, y);
    pinch_finger(SDL_FINGERUP, 1, first, y);
    pinch_finger(SDL_FINGERUP, 2, second + direction * 36, y);
}


/* EN: Verify both pinch directions and use the exact title position to catch a leftover pan.
 * RU: Проверить оба направления масштаба и положение заголовка для выявления лишнего сдвига. */
static int pinch_roundtrip(SDL_Renderer *renderer, unsigned int normal_area)
{
    static int phase; /* Number of confirmed pinch states. */
    static int title_x, title_y; /* Exact title location before the first finger. */
    if (phase == 0)
    {
        if (fill_area(renderer, 0x19bd85) != normal_area || !title(renderer, 0x4b657d, &title_x, &title_y) ||
            pixel(renderer, 100, 588) != 0x192331)
        {
            return 0;
        }
        pinch(1);
        ++phase;
        return 0;
    }
    if (phase == 1)
    {
        if (fill_area(renderer, 0x19bd85) <= normal_area + normal_area / 10 ||
            pixel(renderer, 13, 61) != 0x30445b)
        {
            return 0;
        }
        pinch(-1);
        ++phase;
        return 0;
    }
    if (fill_area(renderer, 0x19bd85) != normal_area || pixel(renderer, title_x, title_y) != 0x4b657d)
    {
        return 0;
    }
    puts("PASS AS3 pinched the table in both directions and cancelled the provisional single-finger drag");
    return 1;
}
