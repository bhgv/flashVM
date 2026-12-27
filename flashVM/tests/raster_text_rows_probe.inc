/* Exercise visible-row capture and retained coverage through a real TextField. */
#if defined(FVM_HAS_FONTS) && defined(FVM_HAS_AGG)
void set_text(FVM_Context *context, FVM_Object *field, const std::string &text)
{
    FVM_Value value;
    expect(fvm_value_string(&value, text.c_str()) == FVM_OK &&
        fvm_object_set(context, field, "text", &value) == FVM_OK, "assign the source draft");
}


void text_frame(FVM_Context *context, FVM_Object *root)
{
    const unsigned width = 143, height = 184, stride = (width + 3) * 4;
    unsigned char actual[stride * height], expected[stride * height];
    std::memset(actual, 0, sizeof(actual));
    std::memset(expected, 0, sizeof(expected));
    const FVM_RasterColor background = {187, 122, 91, 219};
    for (unsigned y = 0; y < height; ++y)
    {
        for (unsigned x = 0; x < width; ++x)
        {
            unsigned char *pixel = expected + y * stride + x * 4;
            pixel[0] = background.r;
            pixel[1] = background.g;
            pixel[2] = background.b;
            pixel[3] = background.a;
        }
    }
    FVM_RasterSurface cached = {actual, width, height, stride};
    FVM_RasterSurface direct = {expected, width, height, stride};
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    FVM_MovieRaster *recording = 0;
    expect(fvm_movieclip_render(context, root, &direct) == FVM_OK &&
        fvm_movie_raster_capture(context, root, &identity, width, height, background, &recording) == FVM_OK &&
        fvm_movie_raster_draw(recording, &cached) == FVM_OK, "render source through direct and detached paths");
    expect(std::memcmp(actual, expected, sizeof(actual)) == 0, "row coverage must match pixels and padding");
    fvm_movie_raster_destroy(recording);
}


void source_text_rows(FVM_Context *context)
{
    FVM_Object *root = 0, *format = 0;
    expect(fvm_standard_text_install(context) == FVM_OK &&
        fvm_standard_text_register_font(context, "Geometry", fvm_test_font, sizeof(fvm_test_font), 0) == FVM_OK,
        "install native text and the analytic face");
    expect(fvm_construct(context, "MovieClip", 0, 0, &root) == FVM_OK && fvm_gc_pin(context, root) == FVM_OK,
        "create the source display list");
    expect(fvm_construct(context, "TextFormat", 0, 0, &format) == FVM_OK && fvm_gc_pin(context, format) == FVM_OK,
        "create a rooted text style");
    FVM_Value args[6];
    fvm_value_string(args, "source");
    const double position[] = {1, 6, 3, 125, 169};
    for (unsigned i = 0; i < sizeof(position) / sizeof(position[0]); ++i)
    {
        fvm_value_number(args + 1 + i, position[i]);
    }
    const FVM_Value field = call(context, root, "createTextField", 6, args);
    expect(field.type == FVM_VALUE_OBJECT, "attach the source field at display depth");
    fvm_value_string(args, "Geometry");
    expect(fvm_object_set(context, format, "font", args) == FVM_OK, "select the analytic face");
    number(context, format, "size", 20);
    fvm_value_undefined(args);
    args[0].type = FVM_VALUE_OBJECT;
    args[0].object = format;
    call(context, field.object, "setNewTextFormat", 1, args);
    fvm_value_boolean(args, 1);
    expect(fvm_object_set(context, field.object, "multiline", args) == FVM_OK, "enable multiline source");
    number(context, field.object, "_alpha", 65);
    const std::string prefix = "AA\nVV\nAV\nVA\nAVA\nVVA\nAAAAV\nVAV";
    std::string tail;
    for (unsigned i = 0; i < 228; ++i)
    {
        tail += "\nAVAAVAVVAVVAVVA";
    }
    set_text(context, field.object, prefix + tail);
    text_frame(context, root);

    FVM_RasterCache *cache = context->text_row_cache;
    unsigned long hits = fvm_raster_cache_hits(cache);
    text_frame(context, root);
    expect(fvm_raster_cache_hits(cache) >= hits + 4, "reuse the unchanged source row coverage");

    hits = fvm_raster_cache_hits(cache);
    set_text(context, field.object, "AAA" + prefix.substr(2) + tail);
    text_frame(context, root);
    expect(fvm_raster_cache_hits(cache) >= hits + 3, "retain unaffected source rows after editing a single line");

    hits = fvm_raster_cache_hits(cache);
    number(context, field.object, "_x", 10);
    text_frame(context, root);
    expect(fvm_raster_cache_hits(cache) >= hits + 4, "integer movement reuses row rasters");

    hits = fvm_raster_cache_hits(cache);
    number(context, field.object, "scroll", 2);
    text_frame(context, root);
    expect(fvm_raster_cache_hits(cache) >= hits + 3, "reuse rows still visible after scrolling");

#ifdef RENDER_JOBS
    number(context, field.object, "scroll", 1);
    number(context, field.object, "_x", 11);
    set_text(context, field.object, prefix + "\nVVAAAA\nAAAAVV\nVAAVVA" + tail);
    FVM_TextFieldScrollInfo view;
    view.struct_size = sizeof(view);
    expect(fvm_textfield_scroll_info(context, field.object, &view) == FVM_OK, "measure the first page");
    text_frame(context, root);
    expect(context->text_halo_queue && context->text_halo_cache &&
        fvm_text_halo_retire(context->text_halo_queue, true) == FVM_OK, "prepare the next screen on a native worker");
    number(context, field.object, "scroll", 2);
    text_frame(context, root);
    expect(fvm_text_halo_retire(context->text_halo_queue, false) == FVM_NOT_FOUND,
        "moving within a viewport does not submit another lookahead");
    const unsigned long prepared_hits = fvm_raster_cache_hits(context->text_halo_cache);
    number(context, field.object, "scroll", view.bottom_scroll + 1);
    text_frame(context, root);
    expect(fvm_raster_cache_hits(context->text_halo_cache) > prepared_hits, "use offscreen coverage on the next screen");

    number(context, field.object, "_x", 12);
    number(context, field.object, "scroll", 1);
    set_text(context, field.object, std::string(13, 'A') + "VAAVAAAAVVV" + std::string(100, 'V') + prefix.substr(2) + tail);
    expect(fvm_textfield_scroll_info(context, field.object, &view) == FVM_OK && view.maxhscroll > view.clip_width,
        "measure a source extending beyond the horizontal viewport");
    text_frame(context, root);
    expect(fvm_text_halo_retire(context->text_halo_queue, true) == FVM_OK, "prepare the next horizontal viewport");
    const unsigned long side_hits = fvm_raster_cache_hits(context->text_halo_cache);
    number(context, field.object, "hscroll", view.clip_width);
    text_frame(context, root);
    expect(fvm_raster_cache_hits(context->text_halo_cache) > side_hits, "use offscreen coverage after horizontal scrolling");
#endif

    number(context, field.object, "scroll", 200);
    number(context, field.object, "hscroll", 7);
    text_frame(context, root);

    number(context, field.object, "_x", 10.5);
    text_frame(context, root); /* Fractional viewport uses the general clipped outline path. */
    expect(fvm_gc_unpin(context, format) == FVM_OK && fvm_gc_unpin(context, root) == FVM_OK,
        "release source fixture roots");
}
#endif
