/* Copyright (c) 2026 bhgv
 * EN: Drive key moves, copies and history through the native timeline grid.
 * RU: Проверить переносы, копии ключей и историю через нативную сетку таймлайна.
 */

enum KeyRetimeStep {
    KEY_START,        /* Open the timeline after the companion appears. */
    KEY_GRID,         /* Wait for the first page with authored keys. */
    KEY_MOVE,         /* Await a valid move outline before committing. */
    KEY_MOVED,        /* Confirm that only the destination has the moved key. */
    KEY_COLLISION,    /* Release over an occupied key. */
    KEY_REFUSED,      /* Start a second move after the refused drop. */
    KEY_ESCAPE,       /* Cancel the second move with Escape. */
    KEY_CANCELLED,    /* Release the canceled contact and start a copy. */
    KEY_PAGE_RIGHT,   /* Await the next page while holding the mouse. */
    KEY_COPY,         /* Release over the copy destination. */
    KEY_COPIED,       /* The visible second page contains the duplicated key. */
    KEY_UNDO,         /* History reveals the restored playhead on page one. */
    KEY_REDO,         /* History reveals the new key on page two. */
    KEY_PAGE_LEFT,    /* Wait for page one while dragging the duplicate back. */
    KEY_MOVED_LEFT,   /* Confirm insertion before an existing key. */
    KEY_BLANK_MOVED,  /* Confirm a blank key moved in the lower layer. */
    KEY_FIRST,        /* Release a refused attempt to move the first key. */
    KEY_FIRST_COPY,   /* Duplicate the first key when its outline clears. */
    KEY_DONE          /* Let the AS observer save the resulting scene. */
};

static enum KeyRetimeStep key_retime_step; /* Current visible acceptance checkpoint. */

/* EN: Track the measured Scene palette when the desktop moves its top edge.
 * RU: Считать координаты от видимого верха палитры Scene при смене раскладки. */
#define RETIME_ACTOR_Y (scene_top + 95)              /* EN/RU: Actor row / строка Actor. */
#define RETIME_BACKDROP_Y (RETIME_ACTOR_Y + 19)      /* EN/RU: Next row / следующая строка. */
#define RETIME_ACTOR_EDGE (RETIME_ACTOR_Y - 8)       /* EN/RU: Drag outline / контур переноса. */
#define RETIME_BACKDROP_EDGE (RETIME_BACKDROP_Y - 8) /* EN/RU: Drag outline / контур переноса. */
#define RETIME_KEY 0x424c51      /* Filled key pixel in the centre of a cell. */
#define RETIME_CURSOR 0xffca6d   /* Active layer's cell at the playhead. */
#define RETIME_ALLOWED 0x188162  /* Outline of a permissible destination. */
#define RETIME_REFUSED 0xc44a42  /* Outline of a protected destination. */


/* EN: Hold a key at its proposed destination so the outline can be rendered.
 * RU: Удержать ключ у назначения, чтобы появилась рамка. */
static void hold_retime_key(int from, int to, int row)
{
    button(SDL_MOUSEBUTTONDOWN, from, row);
    timed_pointer(SDL_GetTicks(), SDL_MOUSEMOTION, 0, to, row);
}


/* EN: Read the rendered timeline, driving one ordered native transition at
 * each checkpoint. The companion mounts the fixture at a 960×640 viewport.
 * RU: Считать таймлайн и вызвать один переход на каждом этапе. Палитра теста
 * открывается в окне 960×640. */
static void inspect_scene_key_retime(SDL_Renderer *renderer)
{
    if (!scene_visible || !getenv("FVM_PAIRED_TEST_SCENE_KEY_RETIME") || key_retime_step == KEY_DONE)
    {
        return;
    }
    const unsigned at_one = ink_pixel(renderer, 584, RETIME_ACTOR_Y);
    const unsigned at_eight = ink_pixel(renderer, 745, RETIME_ACTOR_Y);
    const unsigned at_ten = ink_pixel(renderer, 791, RETIME_ACTOR_Y);
    const unsigned at_fourteen = ink_pixel(renderer, 607, RETIME_ACTOR_Y);
    switch (key_retime_step)
    {
    case KEY_START:
        key_retime_step = KEY_GRID;
        click(630, scene_top + 34);
        break;
    case KEY_GRID:
        if (at_eight == RETIME_KEY && ink_pixel(renderer, 660, scene_top + 39) == RETIME_CURSOR)
        {
            key_retime_step = KEY_MOVE;
            hold_retime_key(745, 791, RETIME_ACTOR_Y);
        }
        break;
    case KEY_MOVE:
        if (at_eight == RETIME_KEY && at_ten != RETIME_KEY &&
            ink_pixel(renderer, 791, RETIME_ACTOR_EDGE) == RETIME_ALLOWED)
        {
            key_retime_step = KEY_MOVED;
            button(SDL_MOUSEBUTTONUP, 791, RETIME_ACTOR_Y);
            puts("PASS SDL previewed a timeline key drag before changing the scene");
        }
        break;
    case KEY_MOVED:
        if (at_eight != RETIME_KEY && at_ten == RETIME_KEY && ink_pixel(renderer, 784, RETIME_ACTOR_Y - 4) == RETIME_CURSOR)
        {
            key_retime_step = KEY_COLLISION;
            hold_retime_key(791, 584, RETIME_ACTOR_Y);
        }
        break;
    case KEY_COLLISION:
        if (at_one == RETIME_KEY && ink_pixel(renderer, 584, RETIME_ACTOR_EDGE) == RETIME_REFUSED)
        {
            key_retime_step = KEY_REFUSED;
            button(SDL_MOUSEBUTTONUP, 584, RETIME_ACTOR_Y);
            puts("PASS SDL marked an occupied key as a refused destination");
        }
        break;
    case KEY_REFUSED:
        if (at_ten == RETIME_KEY && ink_pixel(renderer, 584, RETIME_ACTOR_EDGE) != RETIME_REFUSED)
        {
            key_retime_step = KEY_ESCAPE;
            hold_retime_key(791, 814, RETIME_ACTOR_Y);
        }
        break;
    case KEY_ESCAPE:
        if (ink_pixel(renderer, 814, RETIME_ACTOR_EDGE) == RETIME_ALLOWED)
        {
            key_retime_step = KEY_CANCELLED;
            key(SDL_KEYDOWN, SDLK_ESCAPE, KMOD_NONE);
            key(SDL_KEYUP, SDLK_ESCAPE, KMOD_NONE);
        }
        break;
    case KEY_CANCELLED:
        if (at_ten == RETIME_KEY && ink_pixel(renderer, 814, RETIME_ACTOR_EDGE) != RETIME_ALLOWED)
        {
            key_retime_step = KEY_PAGE_RIGHT;
            button(SDL_MOUSEBUTTONUP, 814, RETIME_ACTOR_Y);
            key(SDL_KEYDOWN, SDLK_LCTRL, KMOD_LCTRL);
            hold_retime_key(791, 865, RETIME_ACTOR_Y);
        }
        break;
    case KEY_PAGE_RIGHT:
        if (at_one == 0xefefef && at_ten == 0xefefef)
        {
            key_retime_step = KEY_COPY;
            timed_pointer(SDL_GetTicks(), SDL_MOUSEMOTION, 0, 607, RETIME_ACTOR_Y);
        }
        break;
    case KEY_COPY:
        if (ink_pixel(renderer, 607, RETIME_ACTOR_EDGE) == RETIME_ALLOWED)
        {
            key_retime_step = KEY_COPIED;
            button(SDL_MOUSEBUTTONUP, 607, RETIME_ACTOR_Y);
            key(SDL_KEYUP, SDLK_LCTRL, KMOD_NONE);
        }
        break;
    case KEY_COPIED:
        if (at_fourteen == RETIME_KEY && ink_pixel(renderer, 600, RETIME_ACTOR_Y - 4) == RETIME_CURSOR)
        {
            key_retime_step = KEY_UNDO;
            shortcut(SDLK_z);
            puts("PASS SDL duplicated a key across timeline pages with Ctrl");
        }
        break;
    case KEY_UNDO:
        if (at_ten == RETIME_KEY && ink_pixel(renderer, 784, RETIME_ACTOR_Y - 4) == RETIME_CURSOR)
        {
            key_retime_step = KEY_REDO;
            shortcut(SDLK_y);
        }
        break;
    case KEY_REDO:
        if (at_fourteen == RETIME_KEY && ink_pixel(renderer, 600, RETIME_ACTOR_Y - 4) == RETIME_CURSOR)
        {
            key_retime_step = KEY_PAGE_LEFT;
            hold_retime_key(607, 566, RETIME_ACTOR_Y);
            puts("PASS SDL undo and redo revealed the restored key on its page");
        }
        break;
    case KEY_PAGE_LEFT:
        if (at_ten == RETIME_KEY && at_eight != RETIME_KEY)
        {
            key_retime_step = KEY_MOVED_LEFT;
            timed_pointer(SDL_GetTicks(), SDL_MOUSEMOTION, 0, 653, RETIME_ACTOR_Y);
            button(SDL_MOUSEBUTTONUP, 653, RETIME_ACTOR_Y);
        }
        break;
    case KEY_MOVED_LEFT:
        if (ink_pixel(renderer, 653, RETIME_ACTOR_Y) == RETIME_KEY && ink_pixel(renderer, 646, RETIME_ACTOR_Y - 4) == RETIME_CURSOR)
        {
            key_retime_step = KEY_BLANK_MOVED;
            drag(699, RETIME_BACKDROP_Y, 722, RETIME_BACKDROP_Y);
        }
        break;
    case KEY_BLANK_MOVED:
        if (ink_pixel(renderer, 716, RETIME_BACKDROP_Y - 4) == RETIME_CURSOR)
        {
            key_retime_step = KEY_FIRST;
            hold_retime_key(584, 630, RETIME_BACKDROP_Y);
        }
        break;
    case KEY_FIRST:
        if (ink_pixel(renderer, 630, RETIME_BACKDROP_EDGE) == RETIME_REFUSED)
        {
            key_retime_step = KEY_FIRST_COPY;
            button(SDL_MOUSEBUTTONUP, 630, RETIME_BACKDROP_Y);
        }
        break;
    case KEY_FIRST_COPY:
        if (ink_pixel(renderer, 630, RETIME_BACKDROP_EDGE) != RETIME_REFUSED)
        {
            key_retime_step = KEY_DONE;
            key(SDL_KEYDOWN, SDLK_LCTRL, KMOD_LCTRL);
            drag(584, RETIME_BACKDROP_Y, 630, RETIME_BACKDROP_Y);
            key(SDL_KEYUP, SDLK_LCTRL, KMOD_NONE);
        }
        break;
    case KEY_DONE:
        break;
    }
}
