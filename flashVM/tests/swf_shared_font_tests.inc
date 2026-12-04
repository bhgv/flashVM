/* Copyright (c) 2026 bhgv
 * EN: Check movie-local font linkage using shared and directly exported faces.
 * RU: Проверить имена связи общих и непосредственно экспортированных шрифтов.
 */


/* EN: Serve the requested shared font movie from the borrowed fixture bytes.
 * RU: Отдать запрошенный фильм со шрифтом из заимствованных байтов теста. */
static FVM_Result read_faces(const char *, const char *reference, FVM_SWFLibrarySource *out, void *data)
{
    const Bytes &film = *static_cast<const Bytes *>(data);
    if (std::strcmp(reference, "faces.swf"))
    {
        return FVM_NOT_FOUND;
    }
    out->bytes = film.begin();
    out->size = film.size();
    out->location = "faces.swf";
    return FVM_OK;
}


#ifdef FVM_HAS_FONTS
/* EN: Compare dynamic field metrics by family and by case-folded linkage.
 * RU: Сверить метрики динамического поля по семейству и имени связи без регистра. */
static void verify_linkage(FVM_Context *context, FVM_Object *root, bool flash8)
{
    FVM_Value args[6], out;
    fvm_value_string(&args[0], "SharedFace");
    fvm_value_string(&args[1], "movieAlias");
    fvm_value_number(&args[2], 5);
    expect(fvm_object_call(context, root, "attachMovie", 3, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_UNDEFINED, "font linkage is separate from visual exports");
    fvm_value_string(&args[0], "dynamic");
    const int geometry[] = {5, 0, 0, 30, 30};
    for (size_t i = 0; i < sizeof(geometry) / sizeof(geometry[0]); ++i)
    {
        fvm_value_number(&args[i + 1], geometry[i]);
    }
    expect(fvm_object_call(context, root, "createTextField", 6, args, &out) == FVM_OK && out.type == FVM_VALUE_OBJECT,
        "create a dynamic field in the linked font scope");
    FVM_Object *field = out.object;
    format(context, field, "Embedded fixture", "setNewTextFormat", false);
    fvm_value_boolean(&out, 1);
    expect(fvm_object_set(context, field, "embedFonts", &out) == FVM_OK, "select embedded text mode");
    fvm_value_string(&out, "A");
    expect(fvm_object_set(context, field, "text", &out) == FVM_OK && width(context, field) == 8,
        "resolve the linked family name at a 16-pixel size");
    format(context, field, "sharedface", "setTextFormat", false);
    expect(width(context, field) == (flash8 ? 8 : 0), "resolve a linkage name only in the Flash 8 profile");
    expect(fvm_object_call(context, field, "getTextFormat", 0, 0, &out) == FVM_OK && out.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, out.object, "font", args) == FVM_OK && args[0].type == FVM_VALUE_STRING &&
        !std::strcmp(args[0].string, "sharedface"), "preserve the requested name and case in the format");
}
#endif


/* EN: Build a library and consume its font in a placed field and dynamic catalog.
 * RU: Собрать библиотеку и использовать её шрифт в размещённом поле и каталоге. */
static void verify_shared_font(FVM_Runtime *runtime, unsigned int tag_kind)
{
    const bool flash8 = tag_kind == 75;
    Bytes source, export_tag, empty;
    tag(source, tag_kind, font(tag_kind));
    u16(export_tag, 1);
    u16(export_tag, 9);
    text(export_tag, "SharedFace");
    tag(source, 56, export_tag);
    tag(source, 1, empty);
    tag(source, 0, empty);
    Bytes library = movie(source, 1);
    library[3] = flash8 ? 8 : 7;

    FVM_Context *context = 0;
    FVM_Object *root = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_swf_set_library_reader(context, "main.swf", read_faces, &library) == FVM_OK, "serve a font library");
    const Bytes imported = movie_bytes(tag_kind, true);
    expect(fvm_load_memory(context, imported.begin(), imported.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK, "resolve a font as a nonvisual dictionary resource");
#ifdef FVM_HAS_FONTS
    expect(fvm_movieclip_advance(context, root, 1) == FVM_OK, "place a field with a shared font");
    verify(runtime, context, root);
    verify_linkage(context, root, flash8);
#endif
    fvm_context_destroy(context);

#ifdef FVM_HAS_FONTS
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_load_memory(context, library.begin(), library.size()) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK,
        "load the same exported face within its own source");
    verify_linkage(context, root, flash8);
    fvm_context_destroy(context);
#endif
}
