/* Copyright (c) 2026 bhgv
 * EN: Configure the paired player's default device font before starting the movie.
 * RU: Настройка стандартного шрифта парного плеера до запуска фильма.
 */
#ifndef FVM_STYXRPC_PLAYER_FONT_H
#define FVM_STYXRPC_PLAYER_FONT_H /* Protect the paired font declarations. */

#include "flashvm/flashvm.h"

#define PLAYER_FONT_FAMILY "Noto Sans Mono"                 /* Name used by TextFormat. */
#define PLAYER_FONT_FILE "fonts/NotoSansMono-Regular.ttf"   /* Path relative to the installed package. */
#define PLAYER_FONT_VFS_PATH "ide-assets/" PLAYER_FONT_FILE /* Path relative to the mounted Styx root. */
#define PLAYER_FONT_ENV "FVM_IDE_FONT"                      /* Trusted launcher path for the installed font. */
#define PLAYER_FONT_LIMIT (4U * 1024U * 1024U)              /* Maximum bytes accepted from either source. */

struct StyxClient;


/* EN: On the movie owner, use the borrowed session and install the font in context.
 * A launcher path makes the font required and supplies a local fallback for the VFS.
 * Return the reading or registration failure before a required movie starts.
 * RU: У владельца фильма установить шрифт в context, используя заимствованный сеанс.
 * Путь от скрипта запуска требует шрифт и даёт резервный локальный источник.
 * Вернуть ошибку чтения или регистрации до запуска фильма, которому нужен шрифт. */
FVM_Result fvm_styxrpc_player_font(FVM_Context *context, struct StyxClient *session);

#endif
