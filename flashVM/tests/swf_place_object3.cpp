/* Copyright (c) 2026 bhgv
 * EN: Drive PlaceObject3 through actual SWF 8 sprite timelines.
 * RU: Проверить PlaceObject3 на настоящих шкалах спрайтов SWF 8.
 */
#include "clip_actions_fixture.hpp"
#include "flashvm/execution.h"


/* EN: Add the SWF 8 flag byte and extension fields before the borrowed ClipActions.
 * RU: Добавить байт флагов SWF 8 и поля расширения перед заимствованными ClipActions. */
static Bytes place3(const Bytes &events, bool move, unsigned char extra_flags, const Bytes &extra)
{
    const Bytes old = clip_place(events, move);
    const size_t action_offset = old.size() - events.size();
    Bytes record;
    record.push_back(events.empty() ? old[0] & 0x7f : old[0]);
    record.push_back(extra_flags);
    for (size_t i = 1; i < action_offset; ++i)
    {
        record.push_back(old[i]);
    }
    for (size_t i = 0; i < extra.size(); ++i)
    {
        record.push_back(extra[i]);
    }
    for (size_t i = 0; i < events.size(); ++i)
    {
        record.push_back(events[i]);
    }
    return record;
}


/* EN: Copy two bounded placement payloads to consecutive frames in a raw SWF.
 * RU: Скопировать два ограниченных размещения в соседние кадры SWF. */
static Bytes placements(unsigned char version, const Bytes &first, const Bytes &second)
{
    Bytes sprite_tags, tags, empty;
    tag(sprite_tags, 1, empty);
    tag(sprite_tags, 0, empty);
    tag(tags, 39, sprite(7, 1, sprite_tags));
    tag(tags, 70, first);
    tag(tags, 1, empty);
    tag(tags, 70, second);
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 2);
    swf[3] = version;
    return swf;
}


/* EN: Verify named instance identity and ClipActions on both placement frames.
 * RU: Проверить идентичность именованного экземпляра и ClipActions в двух кадрах. */
static void play(FVM_Context *context, FVM_ExecutionMode mode, const Bytes &swf)
{
    if (fvm_execution_set_mode(context, mode, 0) != FVM_OK)
    {
        std::exit(EXIT_FAILURE);
    }
    FVM_Object *root = clip_load(context, swf);
    if (fvm_movieclip_advance(context, root, 1) != FVM_OK)
    {
        std::exit(EXIT_FAILURE);
    }
    FVM_Object *actor = get(context, root, "actor").object;
    number(context, actor, "seen", 11);
    if (fvm_movieclip_advance(context, root, 1) != FVM_OK || get(context, root, "actor").object != actor)
    {
        std::exit(EXIT_FAILURE);
    }
    number(context, actor, "seen", 22);
    fvm_gc_unpin(context, root);
}


/* EN: Cover authored placement and reject invalid effect bytes and unsupported linkage.
 * RU: Проверить размещение, повреждённые эффекты и неподдержанные связи. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    FVM_Context *context = clip_context(runtime);
    const Bytes first_events = clip_event_table(8, 2, action(11));
    const Bytes second_events = clip_event_table(8, 2, action(22));
    Bytes extras;
    extras.push_back(0);   /* Empty filter list. */
    extras.push_back(1);   /* Explicit normal blend. */
    extras.push_back(255); /* Authoring bitmap-cache hint. */
    const Bytes first = place3(first_events, false, 7, extras);
    const Bytes second = place3(second_events, true, 0, Bytes());
    const Bytes valid = placements(8, first, second);
    play(context, FVM_EXECUTION_INTERPRETER, valid);
#ifdef JIT
    play(context, FVM_EXECUTION_JIT, valid);
#endif

    FVM_Object *plain = clip_load(context, placements(8, place3(Bytes(), false, 0, Bytes()),
        place3(Bytes(), true, 0, Bytes())));
    fvm_gc_unpin(context, plain);
    clip_load(context, placements(7, first, second), FVM_INVALID_ARGUMENT);
    extras[1] = 3;
    FVM_Object *blended = clip_load(context, placements(8, place3(first_events, false, 7, extras), second));
    fvm_gc_unpin(context, blended);
    extras[1] = 15;
    clip_load(context, placements(8, place3(first_events, false, 7, extras), second), FVM_INVALID_ARGUMENT);
    extras[1] = 0;
    extras[0] = 1;
    clip_load(context, placements(8, place3(first_events, false, 7, extras), second), FVM_INVALID_ARGUMENT);
    clip_load(context, placements(8, place3(first_events, false, 0x80, Bytes()), second), FVM_INVALID_ARGUMENT);
    clip_load(context, placements(8, place3(first_events, false, 0x08, Bytes()), second), FVM_UNSUPPORTED);
    Bytes truncated = first;
    truncated.resize(truncated.size() - 1);
    clip_load(context, placements(8, truncated, second), FVM_INVALID_ARGUMENT);

    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
