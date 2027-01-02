/* Copyright (c) 2026 bhgv
 * EN: Remote fid retirement and immutable attached-root kind observation.
 * RU: Remote fid retirement и observation immutable attached-root kind.
 */
#include "internal.h"


/* EN/RU: See client.h; serialize clunk, then release the independent connection pin.
 * См. client.h; сериализовать clunk, затем поглотить ссылку на соединение. */
void styxclientclunk(StyxFid *fid)
{
    if (fid)
    {
        StyxClient *client = fid->client;
        pthread_mutex_lock(&client->lock);
        styxclunknumber(client, fid->number);
        pthread_mutex_unlock(&client->lock);
        free(fid);
        styxclientfree(client);
    }
}


/* EN/RU: See client.h; root Qid is immutable after successful connection construction.
 * См. client.h; root Qid immutable после успешного создания connection. */
int styxclientrootdirectory(StyxClient *client)
{
    return !client || (client->root.type & QTAUTH) ? -1 : (client->root.type & QTDIR) != 0;
}


/* EN/RU: See client.h; construction fixes transport kind for the client lifetime.
 * См. client.h; construction фиксирует transport kind до конца client lifetime. */
int styxclientcancellable(StyxClient *client)
{
    return client && client->mux != NULL;
}


/* EN/RU: See client.h; borrow pinned fid while observing the walked object's immutable kind.
 * См. client.h; заимствовать pinned fid при чтении immutable kind walked object. */
int styxclientfiddirectory(StyxFid *fid)
{
    return !fid || (fid->qid.type & QTAUTH) ? -1 : (fid->qid.type & QTDIR) != 0;
}


/* EN/RU: See client.h. / См. client.h. */
size_t styxclientfidiounit(const StyxFid *fid)
{
    return fid && fid->opened ? fid->unit : 0;
}


/* EN/RU: See client.h. / См. client.h. */
int styxclientfidcancellable(StyxFid *fid)
{
    return fid && styxclientcancellable(fid->client);
}


/* EN/RU: See client.h. / См. client.h. */
const char *styxclientfidpath(const StyxFid *fid)
{
    return fid && fid->walk_path[0] ? fid->walk_path : NULL;
}



/* EN/RU: See client.h. / См. client.h. */
int styxclientfidwatchable(StyxFid *fid)
{
    return fid && styxclientwatchable(fid->client);
}
