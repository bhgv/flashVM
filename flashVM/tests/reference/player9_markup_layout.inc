/* Copyright (c) 2026 bhgv
 * EN: Check the clipped pixels of wrapped HTML images before and after text replacement.
 * RU: Проверить отсечённые пиксели HTML-изображений до и после замены текста.
 */


/* EN: Check the two embedded boxes and the external image on a detached frame.
 * RU: Сверить два встроенных прямоугольника и внешнее изображение в отдельном кадре. */
bool markup_pixels(Movie &movie, bool images)
{
    const unsigned int width = 128, height = 80;
    unsigned char rgba[4 * width * height] = {};
    FVM_RasterSurface surface = {rgba, width, height, 4 * width};
    const FVM_Result result = fvm_movieclip_render(movie.context, movie.output.root, &surface);
    if (result != FVM_OK)
    {
        std::fprintf(stderr, "HTML image raster failed (%d)\n", result);
        return false;
    }
    const unsigned char green[] = {0x24, 0xb8, 0x77, 0xff};
    const unsigned char blue[] = {0x13, 0x49, 0xc0, 0xff};
    const unsigned int inside[][2] = {{8, 6}, {23, 12}, {116, 5}, {5, 54}};
    const unsigned int outside[][2] = {{27, 6}, {116, 13}, {12, 54}};
    for (size_t i = 0; i < sizeof(inside) / sizeof(*inside); ++i)
    {
        const unsigned char *expected = i < 3 ? green : blue;
        const unsigned char *pixel = rgba + 4 * (width * inside[i][1] + inside[i][0]);
        if ((std::memcmp(pixel, expected, 4) == 0) != images)
        {
            std::fprintf(stderr, "Unexpected HTML image pixel at %u,%u (%02x %02x %02x %02x)\n",
                inside[i][0], inside[i][1], pixel[0], pixel[1], pixel[2], pixel[3]);
            return false;
        }
    }
    for (size_t i = 0; i < sizeof(outside) / sizeof(*outside); ++i)
    {
        const unsigned char *pixel = rgba + 4 * (width * outside[i][1] + outside[i][0]);
        if (!std::memcmp(pixel, green, 4) || !std::memcmp(pixel, blue, 4))
        {
            std::fprintf(stderr, "HTML image painted outside its box at %u,%u\n", outside[i][0], outside[i][1]);
            return false;
        }
    }
    return true;
}


/* EN: Load the movie, paint its floats, then drive it through the plain-text edit.
 * RU: Загрузить фильм, отрисовать изображения и выполнить замену разметки текстом. */
bool markup_layout(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const Bytes &font)
{
    const char *base = "https://image.test/markup.swf";
    PeerMovie peer = {image, "https://image.test/peer.swf?role=icon", 0};
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, base);
    if (result == FVM_OK)
    {
        result = fvm_standard_text_register_font(movie.context, "swf9-test", &font[0], font.size(), 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_set_library_reader(movie.context, base, read_security_peer, &peer);
    }
    for (unsigned int i = 0; result == FVM_OK && i < 2; ++i)
    {
        result = movie.advance();
    }
    const bool drawn = result == FVM_OK && peer.opened == 1 && markup_pixels(movie, true);
    for (unsigned int i = 0; result == FVM_OK && i < 4; ++i)
    {
        result = movie.advance();
    }
    const char *const traces[] = {"left flow true true true", "right flow true", "loading flow true",
        "loaded flow true", "plain flow true true"};
    const bool traced = movie.match(mode, traces, sizeof(traces) / sizeof(*traces), result);
    return drawn && traced && markup_pixels(movie, false);
}
