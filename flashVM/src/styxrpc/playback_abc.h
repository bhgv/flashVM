/* Copyright (c) 2026 bhgv
 * EN: Expose counted native AS3 source snapshots to the paired debugger.
 * RU: Публиковать снимки исходников нативных проектов AS3 парному отладчику.
 */
#ifndef FVM_STYXRPC_PLAYBACK_ABC_H
#define FVM_STYXRPC_PLAYBACK_ABC_H

#include "../core/debug_snapshot.h"
#include "../../../common/debug/abc_source.h"

/* EN: Own the workspace path and borrow hex text from the retained sidecar.
 * RU: Хранить путь проекта и заимствовать hex-текст из удерживаемого файла. */
typedef struct FVM_PlaybackAbcSource
{
    char path[FVM_DEBUG_SOURCE_MAX + 1];  /* Display path, without control characters. */
    const unsigned char *text;           /* Borrowed hexadecimal bytes. */
    size_t size;                         /* Decoded byte count. */
} FVM_PlaybackAbcSource;

/* EN: Retain a bounded view while its caller owns the source sidecar.
 * RU: Хранить ограниченное представление, пока вызывающий владеет файлом. */
typedef struct FVM_PlaybackAbcSources
{
    FVM_PlaybackAbcSource units[FVM_ABC_SOURCE_UNITS]; /* Unit zero is the entry. */
    size_t count;                                    /* Number of admitted units. */
} FVM_PlaybackAbcSources;

/* EN: Return one for an accepted catalog, zero for another format, -1 if invalid.
 * RU: Вернуть 1 для принятого указателя, 0 для другого формата, -1 при ошибке. */
int fvm_playback_abc_read(FVM_PlaybackAbcSources *, const unsigned char *, size_t);

/* EN: Copy exactly source->size decoded bytes to the caller's buffer.
 * RU: Скопировать ровно source->size декодированных байтов в буфер вызывающего. */
void fvm_playback_abc_copy_text(const FVM_PlaybackAbcSource *source, unsigned char *out);

#endif
