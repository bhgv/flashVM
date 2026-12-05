/* Copyright (c) 2026 bhgv
 * EN: Capture owning references, logical registers and interior relocations from a frozen Dis owner.
 * RU: Снять сильные ссылки, логические регистры и внутренние адреса остановленного владельца Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


/* EN: Emit exact parsed images in graph order, with the original entry image first.
 * RU: Записать точные разобранные образы в порядке графа, начиная с образа запуска. */
static int emit_images(const Capture *capture, MigrationBytes *wire)
{
    for (size_t i = 0; i < capture->image_count; i++)
    {
        const Module *module = capture->images[i];
        if (!dvm_migration_put(wire, (uint32_t)module->migration_size) ||
            !dvm_migration_append(wire, module->migration_image, module->migration_size))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Emit each active module instance, local PC, saved module change and frame values.
 * RU: Записать экземпляр, локальный PC, смену модуля и значения каждого кадра. */
static int emit_frames(Capture *capture, MigrationBytes *wire)
{
    for (unsigned i = capture->frame_count; i > 0; i--)
    {
        const DebugFrame *frame = &capture->frames[i - 1];
        const Frame *header = (const Frame *)frame->data;
        uint32_t instance, pc, ordinal;
        if (!dvm_migration_source_object(capture, frame->module, &instance) ||
            !dvm_migration_pc_index(frame->module->m, frame->pc, &pc) ||
            !dvm_migration_type_index(frame->module->m, frame->type, &ordinal) ||
            !dvm_migration_put(wire, instance) || !dvm_migration_put(wire, header->mr != NULL) ||
            !dvm_migration_put(wire, ordinal) || !dvm_migration_put(wire, pc) ||
            !dvm_migration_emit_region(capture, wire, dvm_migration_frame_region(frame)))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Emit numbered objects after all inter-module references are known.
 * RU: Записать пронумерованные объекты после разрешения межмодульных ссылок. */
static int emit_objects(Capture *capture, MigrationBytes *wire)
{
    for (size_t i = 0; i < capture->count; i++)
    {
        SourceObject object = capture->objects[i];
        if ((object.kind == MigrationRecord || object.kind == MigrationArray) &&
            !dvm_migration_source_type(capture, object.region.type, &object.scope, &object.descriptor))
        {
            return 0;
        }
        if (!dvm_migration_put(wire, object.kind) || !dvm_migration_put(wire, object.scope) ||
            !dvm_migration_put(wire, object.descriptor) || !dvm_migration_put(wire, object.count) ||
            !dvm_migration_emit_region(capture, wire, object.region))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Serialize a graph only after every rooted region can be visited.
 * RU: Записать граф после проверки всех укоренённых областей. */
static int encode(Capture *capture, MigrationBytes *wire, uint32_t abi)
{
    const REG *r = &capture->target->registers;
    uint32_t xpc = UINT32_MAX;
    return (!r->xpc || dvm_migration_pc_index(r->M->m, r->xpc, &xpc)) &&
        dvm_migration_append(wire, DVM_MIGRATION_GRAPH, sizeof(DVM_MIGRATION_GRAPH) - 1) &&
        dvm_migration_put(wire, abi) && dvm_migration_put(wire, (uint32_t)capture->image_count) &&
        dvm_migration_put(wire, capture->frame_count) && dvm_migration_put(wire, (uint32_t)capture->count) &&
        dvm_migration_put(wire, xpc) && emit_images(capture, wire) && emit_frames(capture, wire) &&
        emit_objects(capture, wire);
}


/* EN/RU: See state.h. / См. state.h. */
const char *dvm_migration_capture(const DebugTarget *target, MigrationBytes *wire)
{
    uint32_t abi = dvm_migration_abi();
    if (!abi || target->migration.failure)
    {
        return target->migration.failure ? target->migration.failure : "unsupported native layout";
    }
    if (target != dvm_debug_service.targets || target->next || !target->process || target->process->exval != H)
    {
        return "source requires one resident and no active exception";
    }
    Capture capture = {.target = target};
    if (!dvm_migration_capture_frames(&capture))
    {
        return "source needs a complete local Dis stack";
    }
    uint32_t index;
    int valid = dvm_migration_source_image_id(&capture, capture.frames[capture.frame_count - 1].module->m, &index);
    for (unsigned i = 0; valid && i < capture.frame_count; i++)
    {
        valid = dvm_migration_source_object(&capture, capture.frames[i].module, &index) &&
            dvm_migration_discover(&capture, dvm_migration_frame_region(&capture.frames[i]));
    }
    for (size_t i = 0; valid && i < capture.count; i++)
    {
        valid = dvm_migration_discover(&capture, capture.objects[i].region);
    }
    const char *failure = !valid ? "unsupported object in source roots" :
        !encode(&capture, wire, abi) ? "cannot encode source values or address relocations" : NULL;
    for (size_t i = 0; i < capture.count; i++)
    {
        free(capture.objects[i].binding.data);
    }
    free(capture.objects);
    free(capture.images);
    return failure;
}
