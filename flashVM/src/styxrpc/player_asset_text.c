/* Copyright (c) 2026 bhgv
 * EN: Expose help and source text from the paired desktop's VFS.
 * RU: Читать справку и исходники из VFS парной IDE.
 */
#include "player_asset_text.h"
#include "movie_load.h"
#include "flashvm/function.h"
#include "flashvm/standard.h"
#include "flashvm/utf8.h"
#include <stdlib.h>
#include <string.h>

#define HELP_TEXT_LIMIT (16U * 1024U * 1024U) /* Help pages and their indexes. */
#define SOURCE_TEXT_LIMIT (512U * 1024U)      /* One read-only source preview. */


/* [GC:] EN: Read one bounded plain text asset from the reverse VFS. args holds
 * a relative path under root; workspace also accepts UTF-8 and spaces. On success
 * out owns a VM string, or stays undefined for a missing or invalid file.
 * RU: Прочитать ограниченный текст из встречной VFS. args содержит путь под
 * root, workspace также допускает UTF-8 и пробелы. Записать в out строку VM
 * либо оставить undefined, если файл отсутствует или путь недопустим. */
static FVM_Result read_asset_text(FVM_Context *context, const FVM_Value *args, FVM_Value *out,
    struct StyxClient *session, const char *root, size_t limit, int workspace)
{
    char path[1024];
    const size_t prefix = strlen(root);
    unsigned char *bytes;
    size_t i, length, size, characters;
    FVM_Value text;
    FVM_Result result;
    size_t segment = 0;
    fvm_value_undefined(out);
    if (!session || args->type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    length = fvm_value_string_size(args);
    if (!length || length >= sizeof(path) - prefix)
    {
        return FVM_OK;
    }
    memcpy(path, root, prefix);
    for (i = 0; i < length; ++i)
    {
        const unsigned char ch = (unsigned char)args->string[i];
        if (ch == '/')
        {
            if (i == segment)
            {
                return FVM_OK;
            }
            segment = i + 1;
        }
        else if (ch == '.' && i == segment)
        {
            return FVM_OK;
        }
        else if (workspace)
        {
            if (ch < 32 || ch == 127 || ch == '\\')
            {
                return FVM_OK;
            }
        }
        else if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                   (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.'))
        {
            return FVM_OK;
        }
        path[prefix + i] = (char)ch;
    }
    if (length == segment)
    {
        return FVM_OK;
    }
    path[prefix + length] = '\0';
    result = fvm_styxrpc_read_asset(session, path, limit, &bytes, &size);
    if (result != FVM_OK)
    {
        return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
    }
    result = FVM_OK;
    if (!memchr(bytes, 0, size) && fvm_utf8_validate((const char *)bytes, size, &characters) == FVM_UTF8_OK &&
        fvm_value_string_bytes(&text, (const char *)bytes, size) == FVM_OK)
    {
        result = fvm_value_to_string(context, &text, out);
    }
    free(bytes);
    return result;
}


/* [GC:] EN: Read args[0] below the mounted help tree; all state is borrowed.
 * RU: Прочитать args[0] из смонтированного дерева справки; состояние заимствовано. */
static FVM_Result read_help(FVM_Context *context, FVM_Object *self, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *session)
{
    (void)self;
    fvm_value_undefined(out);
    return count == 1 ? read_asset_text(context, args, out, session, "ide-assets/help/", HELP_TEXT_LIMIT, 0) : FVM_OK;
}


/* [GC:] EN: Read args[0] from the workspace or use args[1] to select installed sources.
 * RU: Прочитать args[0] из рабочей области либо по args[1] из установленных исходников. */
static FVM_Result read_source(FVM_Context *context, FVM_Object *self, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *session)
{
    int packaged;
    (void)self;
    fvm_value_undefined(out);
    if (count != 2 || args[1].type != FVM_VALUE_BOOLEAN)
    {
        return FVM_OK;
    }
    packaged = args[1].boolean;
    return read_asset_text(context, args, out, session, packaged ? "ide-assets/source/" : "",
        SOURCE_TEXT_LIMIT, !packaged);
}


/* EN: Return the value of one lowercase ASCII hexadecimal digit, or -1.
 * RU: Вернуть значение строчной шестнадцатеричной цифры ASCII либо -1. */
static int source_hex_digit(char digit)
{
    if (digit >= '0' && digit <= '9')
    {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f')
    {
        return digit - 'a' + 10;
    }
    return -1;
}


/* EN: Convert args[0] between counted UTF-8 and lowercase hex (encode when
 * args[1] is true). Return an owned string or undefined for invalid input.
 * The owner does a bounded memory operation without file or channel access.
 * RU: Преобразовать args[0] между UTF-8 с длиной и строчным hex (кодировать
 * при args[1] == true). Вернуть строку VM либо undefined при неверном входе.
 * Выполняется ограниченное копирование без доступа к файлам и каналам. */
static FVM_Result transcode_source_hex(FVM_Context *context, FVM_Object *self, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    static const char digits[] = "0123456789abcdef";
    size_t size, length, characters, i;
    char *bytes;
    int encode;
    FVM_Value text;
    FVM_Result result = FVM_OK;
    (void)self;
    (void)state;
    fvm_value_undefined(out);
    if (count != 2 || args[0].type != FVM_VALUE_STRING || args[1].type != FVM_VALUE_BOOLEAN)
    {
        return FVM_OK;
    }
    size = fvm_value_string_size(args);
    encode = args[1].boolean;
    if ((encode && (size > SOURCE_TEXT_LIMIT ||
                    fvm_utf8_validate(args[0].string, size, &characters) != FVM_UTF8_OK)) ||
        (!encode && (size % 2 || size / 2 > SOURCE_TEXT_LIMIT)))
    {
        return FVM_OK;
    }
    length = encode ? size * 2 : size / 2;
    bytes = malloc(length ? length : 1);
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (encode)
    {
        for (i = 0; i < size; ++i)
        {
            unsigned char octet = (unsigned char)args[0].string[i];
            bytes[2 * i] = digits[octet >> 4];
            bytes[2 * i + 1] = digits[octet & 15];
        }
    }
    else
    {
        for (i = 0; i < length; ++i)
        {
            int high = source_hex_digit(args[0].string[2 * i]);
            int low = source_hex_digit(args[0].string[2 * i + 1]);
            if (high < 0 || low < 0)
            {
                break;
            }
            bytes[i] = (char)((high << 4) | low);
        }
    }
    if ((encode || (i == length && fvm_utf8_validate(bytes, length, &characters) == FVM_UTF8_OK)) &&
        fvm_value_string_bytes(&text, bytes, length) == FVM_OK)
    {
        result = fvm_value_to_string(context, &text, out);
    }
    free(bytes);
    return result;
}


/* EN/RU: See player_asset_text.h. / См. player_asset_text.h. */
FVM_Result fvm_player_help_text_install(FVM_Context *context, FVM_Object *host, struct StyxClient *session)
{
    return fvm_object_define_method_rooted(context, host, "readHelpFile", read_help, session, NULL);
}


/* EN/RU: See player_asset_text.h. / См. player_asset_text.h. */
FVM_Result fvm_player_asset_text_install(FVM_Context *context, FVM_Object *host, struct StyxClient *session)
{
    FVM_Result result = fvm_player_help_text_install(context, host, session);
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(context, host, "readCrashSource", read_source, session, NULL);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(context, host, "transcodeSourceHex", transcode_source_hex, NULL, NULL);
    }
    return result;
}
