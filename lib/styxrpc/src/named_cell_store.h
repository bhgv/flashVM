/* Copyright (c) 2026 bhgv
 * EN: Registry-owned cells. Call under its operation lock.
 * RU: Ячейки реестра. Вызовы идут под его блокировкой операций.
 */
#ifndef STYXRPC_NAMED_CELL_STORE_H
#define STYXRPC_NAMED_CELL_STORE_H
#include "styxrpc/named_cell.h"

typedef struct NamedCell NamedCell; /* Owned while any fid or transfer pins it. */

typedef struct NamedCells
{
    NamedCell *head; /* First live cell, or NULL. */
    uint64_t latest; /* Last serial. Exhaustion refuses further creation. */
} NamedCells;

typedef struct NamedCellPins
{
    NamedCell **items; /* Owned array of retained cells, or NULL. */
    size_t count;     /* Number of initialized pins. */
    size_t capacity;  /* Allocated pin slots shared across nested records. */
} NamedCellPins;


/* EN: Append the live leases of frame to the caller's pin owner under the lock.
 * On any error the caller releases the combined pins, including partial additions.
 * RU: Добавить аренды frame во владение pins под блокировкой. При ошибке
 * вызывающий освобождает весь набор, включая частичные добавления. */
int styxrpc_cells_pin_frame(NamedCells *, const unsigned char *frame, size_t size, NamedCellPins *);


/* EN: Release all pins and reset the owner under the registry lock.
 * RU: Освободить все удержания и очистить владельца под блокировкой реестра. */
void styxrpc_cells_unpin(NamedCells *, NamedCellPins *);


/* EN: Allocate one leased cell from nonce and a frame already validated for type.
 * RU: Выделить арендованную ячейку из nonce и проверенного кадра типа type. */
NamedCell *styxrpc_cells_create(NamedCells *, const unsigned char *nonce, const void *frame,
    size_t size, unsigned type, unsigned char *token);

/* EN: Acquire the exact live token. NULL for missing cells or overflow.
 * RU: Удержать точный живой жетон. NULL при отсутствии или переполнении. */
NamedCell *styxrpc_cells_attach(NamedCells *, const unsigned char *token);

/* EN: Release one retained cell. Last release frees its value and token.
 * RU: Освободить ссылку. Последняя освобождает значение и жетон. */
void styxrpc_cells_release(NamedCells *, NamedCell *);


/* EN: Withdraw creator authority and cancel its unconsumed offer under the registry lock.
 * RU: Снять права создателя и отменить непринятое предложение под блокировкой реестра. */
void styxrpc_cells_retire_creator(NamedCell *cell);


/* EN: Execute operation on a leased cell under the registry lock. The caller
 * owns the request and returned reply. Successful writes consume *request.
 * creator is true only on the exact fid that created the cell.
 * RU: Выполнить operation на арендованной ячейке под блокировкой реестра.
 * Запрос и ответ принадлежат вызывающему. Успешная запись поглощает *request.
 * creator установлен только у точного fid, создавшего ячейку. */
int styxrpc_cells_execute(NamedCell *cell, int creator, unsigned operation, unsigned char **request,
    size_t length, unsigned char **reply, size_t *reply_size);

/* EN: Count live cells and their aggregate fid leases plus transfer pins under the registry lock.
 * RU: Посчитать живые ячейки, аренды fid и удержания передач под замком реестра. */
void styxrpc_cells_diagnostics(const NamedCells *cells, size_t *count, size_t *holds);
#endif
