/* Copyright (c) 2026 bhgv
 * EN: Clear camera pictures and detach their live source without allocation.
 * RU: Очистка кадров камеры и отсоединение живого источника без выделения памяти.
 */


/* [GC:] EN: Read a managed object link using an already allocated key.
 * RU: Прочитать управляемую ссылку с заранее выделенным ключом. */
FVM_Object *link(FVM_Object *object, const fvm_detail::string &key)
{
    if (!object)
    {
        return 0;
    }
    const Properties::const_iterator value = object->properties.find(key);
    return value != object->properties.end() && value->second.type == FVM_VALUE_OBJECT ?
        value->second.object : 0;
}


/* [GC:] EN: Check native removal markers without using private properties from script.
 * RU: Проверить нативные метки отсоединения без чтения свойств через скрипт. */
bool removed(const State &source, FVM_Object *clip)
{
    for (unsigned int depth = 0; clip && depth < FVM_MOVIECLIP_QUERY_MAX_DEPTH; ++depth)
    {
        FVM_Object *data = 0;
        if (fvm_movieclip_storage::state(clip, data) != FVM_OK)
        {
            return true;
        }
        const Properties::const_iterator marker = data->properties.find(source.detached_key);
        if (marker != data->properties.end() && marker->second.type == FVM_VALUE_NUMBER &&
            marker->second.number == FVM_MOVIECLIP_DETACHED_STATE)
        {
            return true;
        }
        clip = link(data, source.parent_key);
    }
    return clip != 0;
}


/* [GC:] EN: Drop an attached native display picture even if allocation is unavailable.
 * RU: Удалить присоединённый кадр даже при отсутствии свободной памяти. */
void discard(const State &source, FVM_Object *data, FVM_Object *symbol, bool detach)
{
    const Properties::iterator current = data->properties.find(source.paths_key);
    if (current != data->properties.end())
    {
        if (symbol)
        {
            const Properties::const_iterator blank = symbol->properties.find(source.paths_key);
            if (blank != symbol->properties.end())
            {
                current->second = blank->second;
            }
            else
            {
                data->properties.erase(source.paths_key);
            }
        }
        else
        {
            data->properties.erase(source.paths_key);
        }
    }
    data->properties.erase(source.surface_key);
    if (detach)
    {
        data->properties.erase(source.attachment_key);
    }
}


/* [GC:] EN: Prune stale entries and optionally clear or detach all currently linked clips.
 * RU: Убрать устаревшие записи и при необходимости очистить или отсоединить все связанные клипы. */
FVM_Result update_targets(FVM_Context *context, FVM_Object *camera, State &source, bool clear, bool detach)
{
    bool changed = false;
    for (Slots::iterator i = source.targets->indexed.begin(); i != source.targets->indexed.end();)
    {
        FVM_Object *clip = i->second.object, *data = 0;
        const unsigned long slot = i->first;
        ++i;
        if (fvm_movieclip_storage::state(clip, data) != FVM_OK || link(data, source.attachment_key) != camera)
        {
            source.targets->indexed.erase(slot);
            continue;
        }
        FVM_Object *symbol = link(data, source.scene_key);
        const bool remove = detach || !symbol ||
            symbol->properties.find(source.video_key) == symbol->properties.end() || removed(source, clip);
        if (remove || clear)
        {
            discard(source, data, symbol, remove);
            changed = true;
        }
        if (remove)
        {
            source.targets->indexed.erase(slot);
        }
    }
    return changed ? fvm_stage_request_update(context) : FVM_OK;
}
