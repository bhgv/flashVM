/* Copyright (c) 2026 bhgv
 * EN: Merge SWC dictionaries and ABC into one authored SWF 9 project.
 * RU: Связывать словари и ABC библиотек SWC с авторским проектом SWF 9.
 */
#include "swc_internal.h"
#include "swc_tags.h"
#include <stdlib.h>
#include <string.h>

#include "swc_dictionary.inc"


/* EN: Capture the authored FWS for a dictionary merge without retaining writer input.
 * RU: Скопировать авторский FWS для связывания словарей. */
static int capture(void *user, const unsigned char *bytes, size_t size)
{
    Buffer *movie = user;
    swl_bytes(movie, bytes, size);
    return !movie->failed;
}


/* EN: Package the combined ABC and optional authored timeline through existing entry points.
 * RU: Упаковать общий ABC и необязательный таймлайн штатными функциями. */
static int assemble(const SwlOptions *options, const SwlAbcProject *project, const SwlAbcBlock *blocks,
    size_t count, unsigned target, int compressed, SwlWriter writer, void *user, char *error, size_t capacity)
{
    if (target)
    {
        const SwlAbcEncoding encoding = (SwlAbcEncoding)compressed;
        return project->scene ?
            swl_link_abc_scene_ex(project->scene, project->scene_size, blocks, count,
                project->document_class, target, encoding, writer, user, error, capacity) :
            swl_link_abc_movie_ex(options, blocks, count, project->document_class,
                target, encoding, writer, user, error, capacity);
    }
    return project->scene ? swl_link_abc_scene(project->scene, project->scene_size, blocks, count,
        project->document_class, compressed, writer, user, error, capacity) :
        swl_link_abc_movie(options, blocks, count, project->document_class, compressed, writer, user, error, capacity);
}


/* EN: Link the project with either whole archives or a conservative block selection.
 * RU: Связать проект со всеми архивами или с безопасным отбором блоков. */
static int link_project(const SwlOptions *options, const SwlAbcProject *project, unsigned target, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity, int reachable)
{
    if (!project || !writer || !project->blocks || !project->block_count ||
        project->block_count > SWL_OBJECT_LIMIT || project->library_count > SWL_OBJECT_LIMIT ||
        (project->library_count && !project->libraries) || (!project->scene && project->scene_size) ||
        (!target && compressed != 0 && compressed != 1))
    {
        return swl_fail(error, capacity, "invalid SWC project options");
    }
    if (target && !swl_validate_abc_target(target, (SwlAbcEncoding)compressed, error, capacity))
    {
        return 0;
    }
    if (!project->library_count)
    {
        return assemble(options, project, project->blocks, project->block_count, target, compressed, writer, user,
            error, capacity);
    }
    int has_resources = 0;
    size_t count = project->block_count;
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        if (!library->storage || !library->blocks || !library->block_count ||
            library->block_count > SWL_OBJECT_LIMIT - count)
        {
            return swl_fail(error, capacity, "invalid or excessive SWC blocks");
        }
        count += library->block_count;
        has_resources |= library->has_resources;
    }
    SwlAbcBlock *blocks = malloc(count * sizeof(*blocks));
    if (!blocks)
    {
        return swl_fail(error, capacity, "cannot allocate SWC project blocks");
    }
    unsigned char selected[SWL_OBJECT_LIMIT] = {0};
    const int filtered = reachable && swl_swc_select(project, count - project->block_count, selected);
    size_t used = 0, input = 0;
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        for (size_t j = 0; j < library->block_count; ++j, ++input)
        {
            if (!filtered || selected[input])
            {
                blocks[used++] = library->blocks[j];
            }
        }
    }
    memcpy(blocks + used, project->blocks, project->block_count * sizeof(*blocks));
    count = used + project->block_count;
    Buffer movie = {0};
    /* EN: Relocate uncompressed bytes without re-entering the Player gate for AIR.
     * RU: Перенумеровать несжатые данные AIR без повторной проверки как Player. */
    const int raw = compressed == SWL_ABC_AIR_CWS || compressed == SWL_ABC_AIR_FWS ?
        SWL_ABC_AIR_FWS : SWL_ABC_FWS;
    int ok = has_resources ?
        assemble(options, project, blocks, count, target, raw, capture, &movie, error, capacity) :
        assemble(options, project, blocks, count, target, compressed, writer, user, error, capacity);
    free(blocks);
    if (ok && has_resources)
    {
        Buffer merged = {0};
        if (link_assets(project, &movie, used, &merged))
        {
            ok = swl_finish_movie(&merged, compressed, writer, user, error, capacity);
        }
        else
        {
            free(merged.data);
            ok = swl_fail(error, capacity, "invalid SWC character reference, resource or class binding");
        }
    }
    free(movie.data);
    return ok;
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_project(const SwlOptions *options, const SwlAbcProject *project, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    return link_project(options, project, 0, compressed, writer, user, error, capacity, 0);
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_reachable(const SwlOptions *options, const SwlAbcProject *project, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    return link_project(options, project, 0, compressed, writer, user, error, capacity, 1);
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_project_ex(const SwlOptions *options, const SwlAbcProject *project,
    unsigned swf_version, SwlAbcEncoding encoding, SwlWriter writer, void *user,
    char *error, size_t capacity)
{
    if (!swf_version)
    {
        return swl_fail(error, capacity, "invalid ABC movie target or options");
    }
    return link_project(options, project, swf_version, encoding, writer, user, error, capacity, 0);
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_reachable_ex(const SwlOptions *options, const SwlAbcProject *project,
    unsigned swf_version, SwlAbcEncoding encoding, SwlWriter writer, void *user,
    char *error, size_t capacity)
{
    if (!swf_version)
    {
        return swl_fail(error, capacity, "invalid ABC movie target or options");
    }
    return link_project(options, project, swf_version, encoding, writer, user, error, capacity, 1);
}
