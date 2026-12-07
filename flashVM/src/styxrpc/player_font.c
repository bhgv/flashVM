/* Copyright (c) 2026 bhgv
 * EN: Read and register the default device font from the paired application's assets.
 * RU: Чтение и регистрация стандартного шрифта из ресурсов парного приложения.
 */
#include "player_font.h"
#ifdef FVM_HAS_FONTS
#include "movie_load.h"
#include "player_peer.h"
#include "flashvm/standard_text.h"
#endif
#include <stdio.h>
#include <stdlib.h>


/* EN/RU: See player_font.h. / См. player_font.h. */
FVM_Result fvm_styxrpc_player_font(FVM_Context *context, struct StyxClient *session)
{
    const char *local = getenv(PLAYER_FONT_ENV);
    int required = local && *local;
#ifdef FVM_HAS_FONTS
    unsigned char *bytes;
    size_t size;
    FVM_Result result = fvm_styxrpc_read_asset(session, PLAYER_FONT_VFS_PATH, PLAYER_FONT_LIMIT, &bytes, &size);
    if (required && result != FVM_OK && result != FVM_OUT_OF_MEMORY)
    {
        bytes = fvm_styxrpc_player_local_bytes(local, PLAYER_FONT_LIMIT, &size);
        if (bytes)
        {
            result = FVM_OK;
        }
    }
    if (!required && result == FVM_NOT_FOUND)
    {
        result = fvm_styxrpc_read_asset(session, PLAYER_FONT_FILE, PLAYER_FONT_LIMIT, &bytes, &size);
        if (result == FVM_NOT_FOUND)
        {
            return FVM_OK;
        }
    }
    if (result == FVM_OK)
    {
        result = fvm_standard_text_register_font(context, PLAYER_FONT_FAMILY, bytes, size, 0);
    }
    free(bytes);
    if (result != FVM_OK)
    {
        fprintf(stderr, "flashvm_styx_player: cannot load %s from /%s", PLAYER_FONT_FAMILY, PLAYER_FONT_VFS_PATH);
        if (required)
        {
            fprintf(stderr, " or %s", local);
        }
        fprintf(stderr, " (%d)\n", result);
        return result;
    }
    return fvm_standard_text_install(context);
#else
    (void)context;
    (void)session;
    if (required)
    {
        fputs("flashvm_styx_player: the desktop font requires FONTS in the FlashVM build profile\n", stderr);
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
#endif
}
