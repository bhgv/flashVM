/* Copyright (c) 2027 bhgv
 * EN: Check decoded colors in the private SWF window.
 * RU: Проверить декодированные цвета в отдельном окне SWF.
 */


/* EN: Show a broken file followed by red and green pixels. Neither
 * the fallback nor the thumbnail may affect the selected path.
 * RU: Показать испорченный файл, затем красный и зелёный пиксели.
 * Ни значок, ни миниатюра не должны менять выбранный путь. */
static int image_case(FVM_DesktopWindow *view, FVM_Context *context)
{
#ifdef FVM_HAS_IMAGE_CODECS
    static const unsigned char pixels[] = {
        137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 73, 72,
        68, 82, 0, 0, 0, 2, 0, 0, 0, 1, 8, 2, 0, 0,
        0, 123, 64, 232, 221, 0, 0, 0, 15, 73, 68, 65, 84, 120,
        156, 99, 248, 207, 192, 192, 240, 159, 1, 0, 7, 255, 1, 255,
        1, 127, 137, 167, 0, 0, 0, 0, 73, 69, 78, 68, 174, 66,
        96, 130
    };
    SDL_Rect left = {185, 202, 1, 1}, right = {229, 202, 1, 1};
    unsigned char red[4], green[4];
    FILE *file = fopen("pair.PNG", "wb");
    FVM_FileWindow *prompt;
    SDL_Renderer *renderer;
    Uint32 id;
    int good = file && fwrite(pixels, 1, sizeof(pixels), file) == sizeof(pixels);
    if (file)
    {
        fclose(file);
    }
    good = good && fixture("invalid.png", 4, 1700000000);
    prompt = good ? fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0) : 0;
    id = prompt ? prompt_id() : 0;
    renderer = id ? SDL_GetRenderer(SDL_GetWindowFromID(id)) : 0;
    good = renderer && click(prompt, id, 756, 96) && !fvm_file_window_poll(prompt) &&
        !fvm_file_window_poll(prompt) && !fvm_file_window_poll(prompt) &&
        !SDL_RenderReadPixels(renderer, &left, SDL_PIXELFORMAT_RGBA32, red, 4) &&
        !SDL_RenderReadPixels(renderer, &right, SDL_PIXELFORMAT_RGBA32, green, 4) &&
        red[0] > 220 && red[1] < 30 && green[0] < 30 && green[1] > 220;
    if (good)
    {
        good = selected(prompt, id, 185, 202, "/pair.PNG");
    }
    else
    {
        fprintf(stderr, "Missing PNG preview / Нет миниатюры PNG\n");
        fvm_file_window_close(prompt);
    }
    unlink("invalid.png");
    unlink("pair.PNG");
    return good;
#else
    (void)view;
    (void)context;
    return 1;
#endif
}
