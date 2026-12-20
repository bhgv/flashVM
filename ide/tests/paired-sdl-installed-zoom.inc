/* Copyright (c) 2026 bhgv
 * EN: Compare wheel and touch zoom against the same installed SVG on the SDL owner.
 * RU: Сравнить масштабирование колесом и пальцами для одного SVG в потоке SDL.
 */


/* EN: Hold Control for a single wheel step over the foreground pane.
 * RU: Удержать Control на один шаг колеса над передним окном. */
static void installed_wheel(int direction)
{
    SDL_Event modifier = {0};
    SDL_Event scroll = {0};
    modifier.type = SDL_KEYDOWN;
    modifier.key.state = SDL_PRESSED;
    modifier.key.keysym.sym = SDLK_LCTRL;
    modifier.key.keysym.scancode = SDL_SCANCODE_LCTRL;
    modifier.key.keysym.mod = KMOD_LCTRL;
    post(&modifier);
    scroll.type = SDL_MOUSEWHEEL;
    scroll.wheel.y = direction;
    scroll.wheel.preciseY = (float)direction;
    scroll.wheel.mouseX = 155;
    scroll.wheel.mouseY = getenv("FVM_INSTALLED_AS3") ? 20 : 60;
    post(&scroll);
    modifier.type = SDL_KEYUP;
    modifier.key.state = SDL_RELEASED;
    modifier.key.keysym.mod = KMOD_NONE;
    post(&modifier);
}


/* EN: Post one contact on the empty table using normalized coordinates for both stage sizes.
 * RU: Поставить контакт на пустом столе в нормированных координатах для обоих размеров сцены. */
static void installed_contact(Uint32 type, SDL_FingerID identity, float x)
{
    SDL_Event contact = {0};
    contact.type = type;
    contact.tfinger.touchId = 901;
    contact.tfinger.fingerId = identity;
    contact.tfinger.x = x;
    contact.tfinger.y = 0.98f;
    post(&contact);
}


/* EN: Move both fingers symmetrically and vary release order to exercise the contact drain.
 * RU: Сместить пальцы симметрично и поменять порядок отпускания для проверки завершения жеста. */
static void installed_pinch(int direction)
{
    const float narrow = 0.03f;
    const float wide = 0.05f;
    const float start = direction > 0 ? narrow : wide;
    const float end = direction > 0 ? wide : narrow;
    const float center = 0.2f;
    installed_contact(SDL_FINGERDOWN, 1, center - start);
    installed_contact(SDL_FINGERDOWN, 2, center + start);
    installed_contact(SDL_FINGERMOTION, 1, center - end);
    installed_contact(SDL_FINGERMOTION, 2, center + end);
    installed_contact(SDL_FINGERUP, direction > 0 ? 1 : 2, center - direction * end);
    installed_contact(SDL_FINGERUP, direction > 0 ? 2 : 1, center + direction * end);
}


/* EN: Send three steps without waiting. Use table pinch to check the settled window size.
 * RU: Отправить три шага подряд. Щипком стола проверить подтверждённый размер окна. */
static int installed_burst(int area)
{
    static int initial; /* EN/RU: Unscaled area / исходная площадь. */
    static int enlarged; /* EN/RU: Preview at 130% / предпросмотр при 130%. */
    static int phase; /* EN/RU: Last requested change / последнее изменение. */
    if (!phase)
    {
        initial = area;
    }
    else if (phase == 1)
    {
        /* EN/RU: 285 to 395 px of paper after fixed gutters / 285 до 395 пикселей после вычета полей. */
        if (area < initial * 189 / 100 || area > initial * 195 / 100)
        {
            return 0;
        }
        enlarged = area;
    }
    else if (phase == 2 ? area < enlarged * 115 / 100 :
             phase == 3 ? abs(area - enlarged) > enlarged / 100 : abs(area - initial) > initial / 100)
    {
        return 0;
    }
    printf("AS3 burst phase %d area %d\n", phase, area);
    fflush(stdout);
    if (phase == 0 || phase == 3)
    {
        for (int step = 0; step < 3; ++step)
        {
            installed_wheel(phase ? -1 : 1);
        }
    }
    else if (phase < 3)
    {
        installed_pinch(phase == 1 ? 1 : -1);
    }
    else
    {
        puts("PASS AS3 wheel burst and reconciled scale");
    }
    return ++phase > 4;
}


/* EN: Wait for each visible response before issuing the next step. Never treat a blank as zoom out.
 * RU: Дождаться видимого результата перед следующим шагом. Пустой кадр не подтверждает уменьшение. */
static int installed_zoom(int area)
{
    static int initial; /* First visible foreground area in pixels. */
    static int phase;   /* Number of gestures already posted. */
    static int settled; /* EN/RU: Completed AS3 burst / серия AS3 завершена. */
    if (!settled && getenv("FVM_INSTALLED_BURST"))
    {
        settled = installed_burst(area);
        if (!settled)
        {
            return 0;
        }
    }
    if (!phase)
    {
        initial = area;
    }
    else if (phase % 2 ? area <= initial + initial / 12 : abs(area - initial) > initial / 100)
    {
        return 0;
    }
    printf("SVG zoom phase %d area %d\n", phase, area);
    fflush(stdout);
    if (phase < 2)
    {
        installed_wheel(phase ? -1 : 1);
    }
    else if (phase < 4)
    {
        installed_pinch(phase == 2 ? 1 : -1);
    }
    else
    {
        puts("PASS installed wheel and pinch round trips");
        return 1;
    }
    ++phase;
    return 0;
}
