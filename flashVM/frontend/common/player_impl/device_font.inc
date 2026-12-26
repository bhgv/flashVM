/* Copyright (c) 2026 bhgv
 * EN: Register a native desktop default face for authored device text.
 * RU: Регистрация системного шрифта для текста с гарнитурой устройства.
 */

#if defined(FVM_HAS_FONTS)
#define FVM_DESKTOP_FONT_BYTES (16UL * 1024UL * 1024UL) /* Maximum standalone face file. */


/* EN: Read one trusted host face and register it with the owner context.
 * RU: Прочитать один системный шрифт и зарегистрировать его в контексте владельца. */
static FVM_Result register_device_font(FVM_Context *context, const char *path)
{
    FILE *source;
    long length;
    unsigned char *data;
    FVM_Result result;
    source = fopen(path, "rb");
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    if (fseek(source, 0, SEEK_END) || (length = ftell(source)) <= 0 ||
        (unsigned long)length > FVM_DESKTOP_FONT_BYTES || fseek(source, 0, SEEK_SET))
    {
        fclose(source);
        return FVM_INVALID_ARGUMENT;
    }
    data = (unsigned char *)malloc((size_t)length);
    if (!data)
    {
        fclose(source);
        return FVM_OUT_OF_MEMORY;
    }
    result = fread(data, 1, (size_t)length, source) == (size_t)length ?
        fvm_standard_text_register_font(context, "device", data, (size_t)length, 0) : FVM_ERROR;
    free(data);
    fclose(source);
    return result;
}
#endif


/* EN: Register the requested face or a platform default. An application can
 * still use embedded fonts when no device face exists; a trusted prompt must
 * fail closed so the host never asks for consent with missing labels.
 * RU: Зарегистрировать заданную или системную гарнитуру. Приложение может
 * использовать вложенные шрифты; доверенный диалог должен отказаться от
 * показа, чтобы не запрашивать согласие при отсутствующих подписях. */
static FVM_Result prepare_device_font(FVM_Context *context, int required)
{
#if defined(FVM_HAS_FONTS)
    static const char *defaults[] = {
#if defined(_WIN32)
        "C:/Windows/Fonts/arial.ttf",
#elif defined(__APPLE__)
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
#elif defined(__ANDROID__)
        "/system/fonts/Roboto-Regular.ttf",
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
#endif
        NULL
    };
    const char *override;
    size_t index;
    FVM_Result result;
    override = getenv("FLASHVM_DEVICE_FONT");
    if (override && *override)
    {
        return register_device_font(context, override);
    }
    for (index = 0; defaults[index]; ++index)
    {
        result = register_device_font(context, defaults[index]);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
#else
    (void)context;
#endif
    return required ? FVM_NOT_FOUND : FVM_OK;
}
