/* Copyright (c) 2026 bhgv
 * EN: Measure the visible Files palette and choose SVG through its drawn cells.
 * RU: Измерить показ палитры Files и выбрать SVG по отрисованным ячейкам.
 */

/* EN: The SDL owner advances these states at actual presentation boundaries.
 * RU: Поток SDL меняет состояния на границах показа кадров. */
enum FilesPhase
{
    FILES_WAIT_DESKTOP, /* Wait for the first drawn editor header. */
    FILES_READY,        /* The complete desktop is about to be presented. */
    FILES_PRESSED,      /* The toolbar press was queued after presentation. */
    FILES_VISIBLE,      /* The palette is about to be presented. */
    FILES_WAIT_VECTOR,  /* Wait for the newly created SVG, with no imported paths. */
    FILES_VECTOR_READY, /* The blank page and its actual tools are on screen. */
    FILES_WAIT_CHOOSER, /* Wait for the Open file dialog to be painted. */
    FILES_CHOOSER_READY, /* The chooser is ready for optional keyboard filtering. */
    FILES_WAIT_OPEN, /* Wait for the loaded SVG before editing. */
    FILES_OPEN_READY, /* The opened SVG is visible. */
    FILES_DONE          /* Recorded timing and queued the editing scenario. */
};

static enum FilesPhase files_phase; /* Progress in this window. */
static Uint64 files_pressed;        /* Counter when Files enters the SDL queue. */
static unsigned files_closed_pixel; /* Saved pixel behind the closed palette. */


/* EN: Borrow the renderer before present. Wait for the visible editor before
 * taking the background sample, then look for the palette over that sample.
 * RU: Взять растр перед показом. Снять цвет после появления редактора,
 * затем дождаться, пока палитра закроет эту точку. */
static void inspect_files_menu(SDL_Renderer *renderer)
{
    if (!getenv("FVM_PAIRED_TEST_VECTOR"))
    {
        return;
    }
    if (files_phase == FILES_WAIT_DESKTOP && test_title_at(renderer, 200, 78))
    {
        files_closed_pixel = ink_pixel(renderer, 750, 70);
        files_phase = FILES_READY;
    }
    else if (files_phase == FILES_PRESSED && ink_pixel(renderer, 750, 70) != files_closed_pixel)
    {
        files_phase = FILES_VISIBLE;
    }
    else if (files_phase == FILES_WAIT_VECTOR && ink_pixel(renderer, 450, 420) == 0x245ac4 &&
             ink_pixel(renderer, 240, 460) == 0xffffff)
    {
        files_phase = FILES_VECTOR_READY;
    }
    else if (files_phase == FILES_WAIT_CHOOSER && ink_pixel(renderer, 219, 146) == 0xc3d1f3)
    {
        files_phase = FILES_CHOOSER_READY;
    }
    else if (files_phase == FILES_WAIT_OPEN && ink_pixel(renderer, 200, 468) == 0xe04444)
    {
        files_phase = FILES_OPEN_READY;
    }
}


/* EN: After presenting the desktop, press Files. After presenting the menu,
 * measure the completed frame, release the button and open and edit the SVG.
 * RU: Нажать Files после показа рабочего стола. После показа меню записать
 * время, отпустить кнопку, открыть и изменить SVG. */
static void advance_files_menu(void)
{
    if (files_phase == FILES_READY)
    {
        files_phase = FILES_PRESSED;
        files_pressed = SDL_GetPerformanceCounter();
        button(SDL_MOUSEBUTTONDOWN, 929, 68);
    }
    else if (files_phase == FILES_VISIBLE)
    {
        double ms = 1000.0 * (double)(SDL_GetPerformanceCounter() - files_pressed) /
            (double)SDL_GetPerformanceFrequency();
        FILE *timing = fopen("paired-files-latency.txt", "w");
        if (!timing || fprintf(timing, "%.2f\n", ms) < 0 || fclose(timing) != 0)
        {
            perror("paired Files timing");
            exit(2);
        }
        files_phase = FILES_WAIT_VECTOR;
        puts("PASS Files palette presented before release");
        button(SDL_MOUSEBUTTONUP, 929, 68);
        click(811, 100); /* SVG in the second row, middle column. */
    }
    else if (files_phase == FILES_VECTOR_READY)
    {
        files_phase = FILES_WAIT_CHOOSER;
        puts("PASS new SVG shows a blank page and its tools");
        click(929, 68);
        click(859, 100); /* Open in the active SVG editor. */
    }
    else if (files_phase == FILES_CHOOSER_READY)
    {
        files_phase = FILES_WAIT_OPEN;
        text("paired-drawing.svg");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
    }
    else if (files_phase == FILES_OPEN_READY)
    {
        SDL_Event event;
        files_phase = FILES_DONE;
        click(106, 482); /* Rectangle icon in the SVG pane's left rail. */
        drag(230, 523, 365, 593);
        shortcut(SDLK_s);
        memset(&event, 0, sizeof(event));
        event.type = SDL_QUIT;
        post(&event);
    }
}
