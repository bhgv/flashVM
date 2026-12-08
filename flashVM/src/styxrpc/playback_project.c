/* Copyright (c) 2026 bhgv
 * EN: Decode and match a complete bundle of rebuilt playback images.
 * RU: Разобрать и сопоставить полный набор пересобранных образов плеера.
 */
#include "playback_project.h"
#include "movie_load.h"
#include "../core/source_debug_view.h"
#include <string.h>


/* EN: Read a network-order length from four checked bytes at data.
 * RU: Прочитать длину в сетевом порядке из четырёх проверенных байтов data. */
static size_t length32(const unsigned char *data)
{
    return (size_t)data[0] << 24 | (size_t)data[1] << 16 | (size_t)data[2] << 8 | data[3];
}


/* EN: Borrow one FWS/SWD pair in image, using the SWF header to locate the sidecar.
 * RU: Заимствовать пару FWS/SWD в image, определяя границу по заголовку SWF. */
static int image_pair(FVM_PlaybackImage *image, const unsigned char *data, size_t size)
{
    size_t swf;
    if (size < 16 || memcmp(data, "FWS", 3))
    {
        return 0;
    }
    swf = data[4] | (size_t)data[5] << 8 | (size_t)data[6] << 16 | (size_t)data[7] << 24;
    if (swf < 8 || swf > size - 8)
    {
        return 0;
    }
    image->swf = data;
    image->swf_size = swf;
    image->swd_size = size - swf;
    return 1;
}


/* EN: Consume the length-prefixed root or asset at data and advance the remaining span.
 * RU: Прочитать корень либо ресурс с длинами и сдвинуть оставшийся диапазон. */
static int record(FVM_PlaybackImage *image, const unsigned char **data, size_t *size, int root)
{
    size_t path, pair;
    const unsigned char *at = *data;
    if (*size < 8)
    {
        return 0;
    }
    path = length32(at);
    pair = length32(at + 4);
    at += 8;
    if (path > *size - 8 || pair > *size - 8 - path || (root && path))
    {
        return 0;
    }
    if (!root && (path < 2 || at[path - 1] || !fvm_styxrpc_movie_path_canonical((const char *)at, path - 1)))
    {
        return 0;
    }
    if (!image_pair(image, at + path, pair))
    {
        return 0;
    }
    image->path = path ? (const char *)at : NULL;
    *data = at + path + pair;
    *size -= 8 + path + pair;
    return 1;
}


/* EN/RU: See playback_project.h. / См. playback_project.h. */
const FVM_PlaybackImage *fvm_playback_project_asset(const FVM_PlaybackProject *project, const char *path)
{
    size_t i;
    if (project)
    {
        for (i = 0; i < project->count; ++i)
        {
            if (!strcmp(project->assets[i].path, path))
            {
                return &project->assets[i];
            }
        }
    }
    return NULL;
}


/* EN/RU: See playback_project.h. / См. playback_project.h. */
int fvm_playback_project_decode(FVM_PlaybackProject *project, const unsigned char *data, size_t size)
{
    memset(project, 0, sizeof(*project));
    if (size < 4 || memcmp(data, "FVP1", 4))
    {
        return image_pair(&project->root, data, size);
    }
    data += 4;
    size -= 4;
    if (!record(&project->root, &data, &size, 1))
    {
        return 0;
    }
    while (size)
    {
        FVM_PlaybackImage *asset = &project->assets[project->count];
        if (project->count == FVM_PLAYBACK_PROJECT_ASSETS || !record(asset, &data, &size, 0) ||
            fvm_playback_project_asset(project, asset->path))
        {
            memset(project, 0, sizeof(*project));
            return 0;
        }
        ++project->count;
    }
    return 1;
}


/* EN/RU: See playback_project.h. / См. playback_project.h. */
FVM_Result fvm_playback_project_symbols(const FVM_PlaybackProject *project, FVM_Context *context)
{
    const FVM_PlaybackImage *root = &project->root;
    FVM_Result result = fvm_debug_load_swd(context, root->swf, root->swf_size,
        root->swf + root->swf_size, root->swd_size);
    size_t i;
    for (i = 0; result == FVM_OK && i < project->count; ++i)
    {
        const FVM_PlaybackImage *asset = &project->assets[i];
        result = fvm_debug_add_swd(context, asset->swf, asset->swf_size,
            asset->swf + asset->swf_size, asset->swd_size);
    }
    return result;
}
