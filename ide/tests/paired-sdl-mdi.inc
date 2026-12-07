/* Copyright (c) 2026 bhgv
 * EN: Drive the paired MDI scenario with real SDL events on the window thread.
 * RU: Управлять сценарием MDI штатными событиями в потоке окна SDL.
 */

static unsigned int mdi_sequence; /* Last command consumed from the observing movie. */


/* EN: Submit the event indicated by a complete command from the observing movie.
 * RU: Передать событие из полностью записанной команды фильма-наблюдателя. */
static void advance_mdi_fixture(void)
{
    char path[40];
    unsigned int action;
    int x, y;
    char end;
    FILE *command;
    snprintf(path, sizeof(path), "mdi-step-%u.txt", mdi_sequence + 1);
    command = fopen(path, "r");
    if (!command)
    {
        return;
    }
    if (fscanf(command, "%u%d%d%c", &action, &x, &y, &end) != 4 || end != '\n')
    {
        fclose(command);
        return;
    }
    fclose(command);
    ++mdi_sequence;
    switch (action)
    {
    case 1:
    case 2:
        text(action == 1 ? "Первый" : "Второй");
        break;
    case 3:
        shortcut(SDLK_g);
        break;
    case 4:
        resize_test_viewport();
        break;
    case 5:
        click(x, y);
        break;
    case 6:
    case 7:
        key(SDL_KEYDOWN, SDLK_HOME, KMOD_NONE);
        key(SDL_KEYUP, SDLK_HOME, KMOD_NONE);
        text(action == 6 ? "1-" : "2-");
        break;
    case 8:
        shortcut(SDLK_s);
        break;
    case 9:
    case 10:
        text(action == 9 ? "paired-first.txt" : "paired-second.txt");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        key(SDL_KEYUP, SDLK_RETURN, KMOD_NONE);
        break;
    case 11:
        shortcut(SDLK_d);
        break;
    case 12:
    {
        SDL_Event event;
        memset(&event, 0, sizeof(event));
        event.type = SDL_QUIT;
        post(&event);
        break;
    }
    default:
        fprintf(stderr, "paired MDI fixture: unknown action %u\n", action);
        exit(2);
    }
}
