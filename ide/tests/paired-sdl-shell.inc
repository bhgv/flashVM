/* Copyright (c) 2026 bhgv
 * EN: Prove the shell line renders while the paired DisVM is suspended.
 * RU: Проверить отрисовку строки shell при остановленном DisVM.
 */
#include "paired-sdl-scrollbars.inc"

static unsigned shell_phase; /* Menu, terminal, local echo, shell output, exit. */
static unsigned shell_before; /* Pixel signature before injecting any text. */


/* EN: Read sufficient viewport pixels to distinguish the prompt and typed line.
 * RU: Прочитать пиксели области вывода для различения приглашения и строки. */
static unsigned shell_pixels(SDL_Renderer *renderer)
{
    SDL_Rect rect = {92, 80, 795, 540};
    unsigned char pixels[795 * 540 * 3];
    unsigned hash = 0;
    size_t i;
    if (SDL_RenderReadPixels(renderer, &rect, SDL_PIXELFORMAT_RGB24, pixels, rect.w * 3) != 0)
    {
        exit(2);
    }
    for (i = 0; i < sizeof(pixels); i += 17)
    {
        hash = hash * 31 + pixels[i];
    }
    return hash;
}


/* EN: Open the Build menu with real SDL input and keep the verified child PID.
 * RU: Открыть меню Build через SDL и запомнить проверенный PID дочернего процесса. */
static void start_local_shell(void)
{
    const char *scrollbars = getenv("FVM_PAIRED_TEST_SCROLLBARS");
    if (scrollbars)
    {
        start_maximized_scroll(scrollbars);
        return;
    }
    ink_dis = fixture_dis_pid();
    atexit(resume_ink_dis);
    shell_phase = 1;
    click(929, 165);
}


/* EN: Use rendered menu and shell pixels to sequence input without timed sleeps.
 * RU: Упорядочить ввод по пикселям меню и shell без задержек по таймеру. */
static void inspect_local_shell(SDL_Renderer *renderer)
{
    if (getenv("FVM_PAIRED_TEST_SCROLLBARS"))
    {
        inspect_maximized_scroll(renderer);
        return;
    }
    if (shell_phase == 1 && ink_pixel(renderer, 753, 185) == 0x252b2e)
    {
        shell_phase = 2;
        shell_before = shell_pixels(renderer);
        click(764, 197);
    }
    else if (shell_phase == 2 && test_title_at(renderer, 180, 400) && shell_pixels(renderer) != shell_before)
    {
        shell_phase = 3;
        text("echo ready > shell-ready.txt");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
    }
    else if (shell_phase == 3 && access("shell-ready.txt", F_OK) == 0)
    {
        shell_phase = 4;
        shell_before = shell_pixels(renderer);
        suspend_ink_dis();
        text("echo shell-ok > shell-ok.txt");
    }
    else if (shell_phase == 4 && shell_pixels(renderer) != shell_before)
    {
        shell_phase = 5;
        shell_before = shell_pixels(renderer);
        puts("PASS AS shell line changed with Dis suspended");
        resume_ink_dis();
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
    }
    else if (shell_phase == 5 && access("shell-ok.txt", F_OK) == 0)
    {
        SDL_Event quit;
        shell_phase = 6;
        memset(&quit, 0, sizeof(quit));
        quit.type = SDL_QUIT;
        post(&quit);
    }
}
