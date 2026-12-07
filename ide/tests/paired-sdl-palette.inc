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
    FILES_WAIT_GUIDE_SNAP, /* Wait for the selected guide magnet. */
    FILES_GUIDE_SNAP_READY, /* The selected guide magnet is visible. */
    FILES_WAIT_NODE_SNAP, /* Wait for the selected node magnet. */
    FILES_NODE_SNAP_READY, /* Both selected magnets are visible. */
    FILES_WAIT_ZERO, /* Wait for the highlighted origin button. */
    FILES_ZERO_READY, /* The origin button is armed. */
    FILES_WAIT_ORIGIN, /* Wait for the cross on the sheet. */
    FILES_ORIGIN_READY, /* The cross is visible at the chosen point. */
    FILES_WAIT_PICK, /* Wait for the Pick tool to become active. */
    FILES_PICK_READY, /* The Pick tool is active. */
    FILES_WAIT_SELECTION, /* Wait for the bounds of the selected path. */
    FILES_SELECTION_READY, /* The path is selected. */
    FILES_WAIT_STYLE, /* Wait for the visual Style window. */
    FILES_STYLE_READY, /* Style is ready to dismiss. */
    FILES_WAIT_FIELD, /* Wait for the focused X field in the property bar. */
    FILES_FIELD_READY, /* The field is ready to accept the replacement X. */
    FILES_WAIT_POSITION, /* Wait for the edited path and inactive field. */
    FILES_POSITION_READY, /* The X edit has been acknowledged and drawn. */
    FILES_DONE          /* Recorded timing and queued the editing scenario. */
};

static enum FilesPhase files_phase; /* Progress in this window. */
static Uint64 files_pressed;        /* Counter when Files enters the SDL queue. */
static unsigned files_closed_pixel; /* Saved pixel behind the closed palette. */


/* EN: Count light or dark text pixels in a fixture region of at most 300 by 54.
 * RU: Посчитать светлые либо тёмные пиксели текста в области до 300 на 54. */
static unsigned files_text_ink(SDL_Renderer *renderer, SDL_Rect area, int light)
{
    unsigned char rgb[300 * 54 * 3];
    unsigned count = 0;
    int i;
    if (SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGB24, rgb, area.w * 3) != 0)
    {
        fprintf(stderr, "paired desktop text capture: %s\n", SDL_GetError());
        exit(2);
    }
    for (i = 0; i < area.w * area.h * 3; i += 3)
    {
        if ((light && rgb[i] > 175 && rgb[i + 1] > 175 && rgb[i + 2] > 175) ||
            (!light && rgb[i] < 170 && rgb[i + 1] < 170 && rgb[i + 2] < 170))
        {
            count++;
        }
    }
    return count;
}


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
        SDL_Rect title = {110, 76, 140, 18};
        SDL_Rect console = {500, 100, 300, 54};
        if (files_text_ink(renderer, title, 1) < 20 || files_text_ink(renderer, console, 0) < 50)
        {
            fputs("paired desktop omitted its startup title or console text\n", stderr);
            exit(2);
        }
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
    else if (files_phase == FILES_WAIT_CHOOSER && ink_pixel(renderer, 240, 230) == 0xf6f6f6)
    {
        files_phase = FILES_CHOOSER_READY;
    }
    else if (files_phase == FILES_WAIT_OPEN && ink_pixel(renderer, 200, 468) == 0xe04444 &&
             ink_pixel(renderer, 345, 409) == 0xdee1ee && ink_pixel(renderer, 412, 433) == 0xd8e0de)
    {
        files_phase = FILES_OPEN_READY;
    }
    else if (files_phase == FILES_WAIT_GUIDE_SNAP && ink_pixel(renderer, 345, 409) == 0xbf9be1)
    {
        files_phase = FILES_GUIDE_SNAP_READY;
    }
    else if (files_phase == FILES_WAIT_NODE_SNAP && ink_pixel(renderer, 367, 409) == 0xbf9be1)
    {
        files_phase = FILES_NODE_SNAP_READY;
    }
    else if (files_phase == FILES_WAIT_ZERO && ink_pixel(renderer, 389, 409) == 0xbf9be1)
    {
        files_phase = FILES_ZERO_READY;
    }
    else if (files_phase == FILES_WAIT_ORIGIN && ink_pixel(renderer, 389, 409) == 0xdee1ee &&
             ink_pixel(renderer, 300, 490) != 0xffffff)
    {
        files_phase = FILES_ORIGIN_READY;
    }
    else if (files_phase == FILES_WAIT_PICK && ink_pixel(renderer, 102, 413) == 0xaed4f2)
    {
        files_phase = FILES_PICK_READY;
    }
    else if (files_phase == FILES_WAIT_SELECTION && ink_pixel(renderer, 174, 520) == 0x6390d7)
    {
        files_phase = FILES_SELECTION_READY;
    }
    else if (files_phase == FILES_WAIT_STYLE && ink_pixel(renderer, 297, 412) == 0xa0b2af)
    {
        files_phase = FILES_STYLE_READY;
    }
    else if (files_phase == FILES_WAIT_FIELD && ink_pixel(renderer, 147, 407) == 0x326caa)
    {
        files_phase = FILES_FIELD_READY;
    }
    else if (files_phase == FILES_WAIT_POSITION && ink_pixel(renderer, 147, 407) == 0xa4afb5 &&
             ink_pixel(renderer, 242, 485) == 0xe04444)
    {
        files_phase = FILES_POSITION_READY;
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
        puts("PASS editor title and console text visible before input");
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
        click(859, 100); /* SVG in the second row, right column. */
    }
    else if (files_phase == FILES_VECTOR_READY)
    {
        files_phase = FILES_WAIT_CHOOSER;
        puts("PASS new SVG shows a blank page and its tools");
        click(929, 68);
        click(761, 67); /* Open is the first Files action. */
    }
    else if (files_phase == FILES_CHOOSER_READY)
    {
        files_phase = FILES_WAIT_OPEN;
        text("paired-drawing.svg");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
    }
    else if (files_phase == FILES_OPEN_READY)
    {
        files_phase = FILES_WAIT_GUIDE_SNAP;
        click(345, 409);
    }
    else if (files_phase == FILES_GUIDE_SNAP_READY)
    {
        files_phase = FILES_WAIT_NODE_SNAP;
        click(367, 409);
    }
    else if (files_phase == FILES_NODE_SNAP_READY)
    {
        files_phase = FILES_WAIT_ZERO;
        click(389, 409);
    }
    else if (files_phase == FILES_ZERO_READY)
    {
        files_phase = FILES_WAIT_ORIGIN;
        click(300, 490);
    }
    else if (files_phase == FILES_ORIGIN_READY)
    {
        files_phase = FILES_WAIT_PICK;
        click(106, 416);
    }
    else if (files_phase == FILES_PICK_READY)
    {
        files_phase = FILES_WAIT_SELECTION;
        click(198, 480);
    }
    else if (files_phase == FILES_SELECTION_READY)
    {
        files_phase = FILES_WAIT_STYLE;
        click(420, 416);
    }
    else if (files_phase == FILES_STYLE_READY)
    {
        files_phase = FILES_WAIT_FIELD;
        key(SDL_KEYDOWN, SDLK_ESCAPE, KMOD_NONE);
        click(155, 416);
    }
    else if (files_phase == FILES_FIELD_READY)
    {
        files_phase = FILES_WAIT_POSITION;
        text("-400");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
    }
    else if (files_phase == FILES_POSITION_READY)
    {
        SDL_Event event;
        files_phase = FILES_DONE;
        puts("PASS SVG toolbar opened Style and edited X in place after toggling magnets and setting zero");
        click(345, 409); /* Restore the fixture's original snapping options. */
        click(367, 409);
        click(106, 482); /* Rectangle icon in the SVG pane's left rail. */
        drag(230, 523, 365, 593);
        shortcut(SDLK_s);
        memset(&event, 0, sizeof(event));
        event.type = SDL_QUIT;
        post(&event);
    }
}
