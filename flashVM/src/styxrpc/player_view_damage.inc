/* Copyright (c) 2026 bhgv
 * EN: Keep pane invalidations ordered and root their clips until the owner can capture them.
 * RU: Хранить изменения панелей по порядку и удерживать клипы до записи владельцем.
 */
#ifdef FVM_STYXRPC_ASYNC_RASTER
#include <stdint.h>

/* EN: Only local editor input may bypass detached desktop work.
 * RU: Только локальный ввод редактора может обойти независимую отрисовку стола. */
static int priority_editor_pending(const FVM_PairedView *view)
{
    return view->damage_count == 1 && view->damage[0].editor_input != PAIRED_PANE_PREVIEW;
}


/* EN: Format the bounded slot's property name without using a guest-supplied key.
 * RU: Сформировать имя свойства слота без использования гостевого ключа. */
static void damage_property(char name[sizeof("paintPane00")], unsigned slot)
{
    memcpy(name, "paintPane00", sizeof("paintPane00"));
    name[9] = (char)('0' + slot / 10);
    name[10] = (char)('0' + slot % 10);
}


/* EN: Read the clip rooted by the movie owner. The result is only valid on that owner.
 * RU: Прочитать удерживаемый клип. Результат доступен только владельцу фильма. */
static int damage_clip(FVM_Context *context, FVM_Object *host, unsigned slot, FVM_Value *clip)
{
    char name[sizeof("paintPane00")];
    damage_property(name, slot);
    return fvm_object_get(context, host, name, clip) == FVM_OK && clip->type == FVM_VALUE_OBJECT;
}


/* EN: Release the chosen FIFO entry and its managed root after presenting it.
 * RU: Снять выбранную запись очереди и её корень после показа. */
static void retire_damage(FVM_PairedView *view, FVM_Context *context, FVM_Object *host, unsigned at)
{
    FVM_Value empty;
    char name[sizeof("paintPane00")];
    damage_property(name, view->damage[at].slot);
    fvm_value_undefined(&empty);
    (void)fvm_object_set(context, host, name, &empty);
    if (view->damage[at].editor_input != PAIRED_PANE_PREVIEW)
    {
        ++view->activity;
    }
    --view->damage_count;
    memmove(view->damage + at, view->damage + at + 1, (view->damage_count - at) * sizeof(*view->damage));
}


/* EN: A geometry or unsupported whole-scene update supersedes all smaller invalidations.
 * RU: Изменение геометрии или общий кадр заменяют очередь частичных обновлений. */
static void discard_damage(FVM_PairedView *view, FVM_Context *context, FVM_Object *host)
{
    while (view->damage_count)
    {
        retire_damage(view, context, host, view->damage_count - 1);
    }
}


/* EN: Accumulate stage edges in the pane's local pixel grid. A missing
 * rectangle means the entire pane can have changed.
 * RU: Добавить границы сцены в пиксельных координатах панели. Отсутствие
 * прямоугольника означает, что могла измениться вся панель. */
static void extend_damage(PairedDamage *entry, const int *edges)
{
    unsigned i;
    if (!edges)
    {
        entry->bounded = 0;
    }
    if (entry->bounded)
    {
        for (i = 0; i < 4; ++i)
        {
            int edge = edges[i] - (i % 2 == 0 ? entry->bounds.x : entry->bounds.y);
            if (!entry->serial || (i < 2 && edge < entry->dirty[i]) || (i >= 2 && edge > entry->dirty[i]))
            {
                entry->dirty[i] = edge;
            }
        }
    }
}


/* EN: Coalesce repeated edits to the same clip. Keep separate panes in FIFO order.
 * A progressive stream may show intermediate revisions until stopped. Return
 * zero if a full frame is needed to cover a changed or unindexed subtree.
 * RU: Объединить повторные изменения клипа и сохранить порядок разных панелей.
 * Разрешить промежуточные кадры в растущем предпросмотре. Вернуть ноль, если
 * изменившееся или неизвестное поддерево требует полного кадра. */
static int queue_damage(FVM_PairedView *view, FVM_Context *context, FVM_Object *host,
    unsigned long revision, unsigned key, const FVM_Value *clip, int progressive, const int *edges)
{
    PairedDamage next;
    unsigned slot, i;
    uint32_t used = 0;
    char name[sizeof("paintPane00")];
    for (i = 0; i < view->damage_count; ++i)
    {
        PairedDamage *entry = view->damage + i;
        used |= UINT32_C(1) << entry->slot;
        if (entry->key == key)
        {
            FVM_Value existing;
            if (!damage_clip(context, host, entry->slot, &existing) || existing.object != clip->object)
            {
                return 0;
            }
            if (entry->progressive != progressive)
            {
                entry->progressive = progressive;
                entry->first = revision;
            }
            extend_damage(entry, edges);
            entry->serial = revision;
            entry->settled_editor = 0;
            entry->editor_input = PAIRED_PANE_PREVIEW;
            return 1;
        }
    }
    if (view->damage_count == PAIRED_DAMAGE_LIMIT)
    {
        return 0;
    }
    memset(&next, 0, sizeof(next));
    next.bounds.index = (size_t)-1;
    if (!fvm_movie_raster_pane_damage(view->displayed_recording, key, &next.bounds))
    {
        return 0;
    }
    for (slot = 0; used & (UINT32_C(1) << slot); ++slot)
    {
    }
    next.key = key;
    next.first = revision;
    next.slot = slot;
    next.progressive = progressive;
    next.bounded = edges != NULL;
    extend_damage(&next, edges);
    next.serial = revision;
    damage_property(name, slot);
    if (fvm_object_set(context, host, name, clip) != FVM_OK)
    {
        return 0;
    }
    view->damage[view->damage_count++] = next;
    return 1;
}
#endif
