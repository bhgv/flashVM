/* Copyright (c) 2026 bhgv
 * EN: Apply admitted cell requests for the named registry under its lock.
 * RU: Выполнять принятые запросы ячеек под блокировкой именованного реестра.
 */
#include "named_value_wire.h"


/* EN: Apply one complete cell command under the registry's operation lock.
 * RU: Выполнить полную команду ячейки под блокировкой операций реестра. */
static int cell_request(StyxRpcNamedEndpoint *endpoint)
{
    NamedCells *cells = &endpoint->registry->cells;
    unsigned char *reply = NULL;
    size_t reply_size = 0;
    int accepted = 0;
    pthread_mutex_lock(&endpoint->registry->lock);
    switch (endpoint->header[0])
    {
    case STYXRPC_CELL_NEW:
    case STYXRPC_CELL_NEW_TYPED:
    {
        const int typed = endpoint->header[0] == STYXRPC_CELL_NEW_TYPED;
        const size_t prefix = typed ? STYXRPC_CELL_TYPE_PREFIX : 0;
        const unsigned type = typed ? endpoint->frame.body[0] : STYXRPC_CELL_ANY;
        const unsigned char *frame = endpoint->frame.body + prefix;
        const size_t size = endpoint->frame.length - prefix;
        if ((!typed || type != STYXRPC_CELL_ANY) && styxrpc_cell_accepts(type, frame, size))
        {
            unsigned char nonce[STYXRPC_CELL_NONCE];
            StyxRpcNamedRegistry *registry = endpoint->registry;
            if (registry->entropy && registry->entropy(registry->entropy_state, nonce, sizeof(nonce)))
            {
                reply = malloc(STYXRPC_CELL_TOKEN);
                if (reply)
                {
                    endpoint->cell = styxrpc_cells_create(cells, nonce, frame, size, type, reply);
                    reply_size = STYXRPC_CELL_TOKEN;
                    accepted = endpoint->cell != NULL;
                    endpoint->cell_creator = accepted;
                }
            }
        }
        break;
    }
    case STYXRPC_CELL_ATTACH:
        endpoint->cell = styxrpc_cells_attach(cells, endpoint->frame.body);
        accepted = endpoint->cell != NULL;
        break;
    default:
        accepted = styxrpc_cells_execute(endpoint->cell, endpoint->cell_creator, endpoint->header[0],
            &endpoint->frame.body, endpoint->frame.length, &reply, &reply_size);
        break;
    }
    free(endpoint->frame.body);
    if (!accepted)
    {
        free(reply);
        reply = NULL;
        reply_size = 0;
    }
    endpoint->frame.body = reply;
    endpoint->frame.length = reply_size;
    endpoint->ready = reply != NULL;
    pthread_mutex_unlock(&endpoint->registry->lock);
    return accepted;
}
