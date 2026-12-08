/* Copyright (c) 2026 bhgv
 * EN: Attach symbol files selected explicitly on the playback owner's command line.
 * RU: Подключать карты, явно выбранные в командной строке владельца плеера.
 */
#include "flashvm/source_debug.h"


/* EN: Borrow the two paths of one supplemental SWF/SWD pair.
 * RU: Заимствовать два пути дополнительной пары SWF и SWD. */
typedef struct PlayerSymbolPair
{
    const char *swf; /* Canonical movie input, used to identify the map. */
    const char *swd; /* Debugger information associated with swf. */
} PlayerSymbolPair;


/* EN: Retain launch paths until every playback session exits.
 * RU: Удерживать пути запуска до завершения всех сеансов плеера. */
typedef struct PlayerSymbolFiles
{
    const char *primary; /* Optional SWD for the initially played movie. */
    PlayerSymbolPair pairs[FVM_SWD_MAX_IMAGES]; /* Extra explicitly selected pairs. */
    size_t count;        /* Number of used pairs. */
} PlayerSymbolFiles;


/* EN: Read both files under their usual limits. context copies valid maps.
 * Free each input on success or error, including when rebuilding the main SWF.
 * RU: Прочитать оба файла с обычными ограничениями. Контекст копирует карту.
 * Освободить входные буферы при любом результате, включая пересборку фильма. */
static FVM_Result attach_symbol_files(FVM_Context *context, const PlayerSymbolFiles *files)
{
    size_t i;
    for (i = 0; i < files->count; ++i)
    {
        const PlayerSymbolPair *pair = &files->pairs[i];
        size_t swf_size = 0, swd_size = 0;
        unsigned char *swf = fvm_styxrpc_player_local_bytes(pair->swf, FVM_SWF_DEFAULT_LIMIT, &swf_size);
        unsigned char *swd = fvm_styxrpc_player_local_bytes(pair->swd, FVM_SWD_MAX_BYTES, &swd_size);
        FVM_Result result = swf && swd ? fvm_debug_load_swd(context, swf, swf_size, swd, swd_size) : FVM_NOT_FOUND;
        free(swd);
        free(swf);
        if (result != FVM_OK)
        {
            fprintf(stderr, "flashvm_styx_player: cannot attach SWD %s to %s (%d)\n", pair->swd, pair->swf, (int)result);
            return result;
        }
    }
    return FVM_OK;
}
