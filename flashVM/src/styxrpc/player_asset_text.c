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
    return result;
}
