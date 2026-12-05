/* Copyright (c) 2026 bhgv
 * EN: Capture owning references, logical registers and interior relocations from a frozen Dis owner.
 * RU: Снять сильные ссылки, логические регистры и внутренние адреса остановленного владельца Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "runt.h"
#include "runqueue.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "launch_files_internal.h"
#include "state_source.h"
#include "ids.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "terminal_launch/paired_ui.h"
#endif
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
        SourceObject *entry = &capture->objects[i];
        if (entry->kind == MigrationChannel && !dvm_migration_emit_channel(capture, entry))
        {
            return 0;
        }
        SourceObject object = *entry;
        if (object.kind == MigrationRemoteLink)
        {
            size_t image = 0;
            while (image < capture->image_count && capture->images[image] != object.import_owner)
            {
                image++;
            }
            if (image == capture->image_count)
            {
                return 0;
            }
            object.scope = (uint32_t)image;
        }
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


/* EN: Select one member's source registers and frame regions.
 * RU: Выбрать регистры и кадры одного исходного резидента. */
static void select_member(Capture *capture, SourceMember *member)
{
    capture->target = member->target;
    capture->frames = member->frames;
    capture->frame_count = member->frame_count;
}


/* EN: Convert a still-live wait's original queue timestamp to its compact one-based rank.
 * RU: Преобразовать порядок исходной постановки живого ожидания в компактный номер с единицы. */
static uint32_t wait_rank(const Capture *capture, size_t index)
{
    uint64_t order = capture->members[index].target->migration_wait_order;
    if (!order)
    {
        return 0;
    }
    uint32_t rank = 1;
    for (size_t i = 0; i < capture->member_count; i++)
    {
        uint64_t other = capture->members[i].target->migration_wait_order;
        if (other && other < order)
        {
            rank++;
        }
    }
    return rank;
}


/* EN: Serialize every original PC and restore parent relationships within the same graph.
 * RU: Записать каждый исходный PC и родительские связи в одном графе. */
static int encode(Capture *capture, MigrationBytes *wire, uint32_t abi)
{
    if (!dvm_migration_append(wire, DVM_MIGRATION_IDENTITIES, sizeof(DVM_MIGRATION_IDENTITIES) - 1) ||
        !dvm_migration_put(wire, abi) || !dvm_migration_put(wire, (uint32_t)capture->image_count) ||
        !dvm_migration_put(wire, (uint32_t)capture->member_count) ||
        !dvm_migration_put(wire, (uint32_t)capture->count))
    {
        return 0;
    }
    uint32_t flags = (capture->ui_provider ? DVM_CONT_PAIRED : 0U) |
        (capture->script_scope ? DVM_CONT_SCRIPT_SCOPE : 0U) |
        (capture->file_tables ? DVM_CONT_FILE_TABLES : 0U);
    const DVM_RuntimeProcess *root = (const DVM_RuntimeProcess *)capture->members[0].target->process;
    if (!dvm_migration_put(wire, flags) ||
        !dvm_migration_put(wire, (uint32_t)dvm_migration_ids_last(root->migration_ids)))
    {
        return 0;
    }
    if (capture->ui_provider)
    {
        size_t length = strlen(capture->ui_document);
        if (!dvm_migration_put(wire, capture->ui_input) || !dvm_migration_put(wire, capture->ui_output) ||
            !dvm_migration_put(wire, capture->ui_fresh) || !dvm_migration_put(wire, (uint32_t)length) ||
            !dvm_migration_append(wire, capture->ui_document, length))
        {
            return 0;
        }
    }
    if (!emit_images(capture, wire))
    {
        return 0;
    }
    for (size_t i = 0; i < capture->member_count; i++)
    {
        SourceMember *member = &capture->members[i];
        select_member(capture, member);
        const REG *r = &member->target->registers;
        const DVM_LaunchFiles *files = ((const DVM_RuntimeProcess *)member->target->process)->launch_files;
        uint32_t xpc = UINT32_MAX;
        if ((r->xpc && !dvm_migration_pc_index(r->M->m, r->xpc, &xpc)) ||
            !dvm_migration_put(wire, member->parent) ||
            !dvm_migration_put(wire, member->frame_count) || !dvm_migration_put(wire, xpc) ||
            !dvm_migration_put(wire, wait_rank(capture, i)) ||
            (capture->file_tables && (!dvm_migration_put(wire, member->file_owner) ||
             !dvm_migration_put(wire, files->hidden) || !dvm_migration_put(wire, files->reserved))) ||
            !dvm_migration_put(wire, (uint32_t)dvm_process_guest_pid(member->target->process)) ||
            !dvm_migration_source_alt(capture) || !emit_frames(capture, wire))
        {
            return 0;
        }
    }
    select_member(capture, &capture->members[0]);
    capture->alt_guard_count = 0;
    return emit_objects(capture, wire);
}


/* EN: Verify a retained owner in the job's shared namespace.
 * RU: Проверить удержанного владельца в общем пространстве задачи. */
static int compatible_member(const DebugTarget *target, const DVM_RuntimeProcess *root)
{
    if (!target->requested || !target->native_ready || !target->process || !target->boundary ||
        target->fault || target->terminate || target->migration.failure ||
        !__atomic_load_n(&target->interpreter_only, __ATOMIC_ACQUIRE) || target->process->exval != H)
    {
        return 0;
    }
    const DVM_RuntimeProcess *process = (const DVM_RuntimeProcess *)target->process;
    return process->namespace_group == root->namespace_group && process->launch_files &&
        !process->remote_call_context;
}


/* EN: Acquire all other retained cards under the already held registry lock.
 * RU: Удержать остальные остановленные карточки под уже занятым замком реестра. */
static const char *capture_members(Capture *capture, DebugTarget *target)
{
    capture->members[0].target = target;
    size_t filled = 1;
    for (DebugTarget *member = dvm_debug_service.targets; member; member = member->next)
    {
        if (member != target && member->migration_job == target->migration_job)
        {
            fvm_port_sync_lock(member->wake);
            capture->members[filled++].target = member;
        }
    }
    capture->members[0].parent = UINT32_MAX;
    for (size_t i = 1; i < capture->member_count; i++)
    {
        size_t least = i;
        for (size_t j = i + 1; j < capture->member_count; j++)
        {
            if (capture->members[j].target->pid < capture->members[least].target->pid)
            {
                least = j;
            }
        }
        const DebugTarget *earlier = capture->members[i].target;
        capture->members[i].target = capture->members[least].target;
        capture->members[least].target = earlier;
    }
    const DVM_RuntimeProcess *root = (const DVM_RuntimeProcess *)target->process;
    capture->script_scope = root->script_scope == target->pid;
    capture->file_tables = capture->script_scope;
    for (size_t i = 0; i < capture->member_count; i++)
    {
        SourceMember *member = &capture->members[i];
        if (!compatible_member(member->target, root))
        {
            return "source residents need retained interpreter boundaries and shared launch grants";
        }
        if (i)
        {
            int parent = ((const DVM_RuntimeProcess *)member->target->process)->parent_pid;
            size_t j = 0;
            while (j < i && capture->members[j].target->pid != parent)
            {
                j++;
            }
            if (j == i)
            {
                return "source contains a resident outside the selected job";
            }
            member->parent = (uint32_t)j;
        }
        const DVM_LaunchFiles *files = ((const DVM_RuntimeProcess *)member->target->process)->launch_files;
        size_t first = 0;
        while (first < i &&
            ((const DVM_RuntimeProcess *)capture->members[first].target->process)->launch_files != files)
        {
            first++;
        }
        member->file_owner = (uint32_t)first;
        capture->file_tables |= first != 0;
        select_member(capture, member);
        if (!dvm_migration_capture_frames(capture))
        {
            return "source needs a complete local Dis stack";
        }
        member->frame_count = capture->frame_count;
    }
    return NULL;
}


/* EN: Enroll roots while all selected residents remain inactive.
 * RU: Зарегистрировать корни, пока все выбранные резиденты не исполняются. */
static int enroll_roots(Capture *capture)
{
    const SourceMember *root = &capture->members[0];
    uint32_t index;
    if (!dvm_migration_source_image_id(capture, root->frames[root->frame_count - 1].module->m, &index))
    {
        return 0;
    }
    for (size_t i = 0; i < capture->member_count; i++)
    {
        select_member(capture, &capture->members[i]);
        for (unsigned j = 0; j < capture->frame_count; j++)
        {
            DebugFrame *frame = &capture->frames[j];
            if (!dvm_migration_source_object(capture, frame->module, &index) ||
                !dvm_migration_discover(capture, dvm_migration_frame_region(frame)))
            {
                return 0;
            }
        }
    }
    select_member(capture, &capture->members[0]);
    for (size_t i = 0; i < capture->count; i++)
    {
        if (!dvm_migration_discover(capture, capture->objects[i].region))
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See state.h. / См. state.h. */
const char *dvm_migration_capture(DebugTarget *target, MigrationBytes *wire)
{
    uint32_t abi = dvm_migration_abi();
    if (!abi || target->migration.failure)
    {
        return target->migration.failure ? target->migration.failure : "unsupported native layout";
    }
    if (!target->process)
    {
        return "source resident is unavailable";
    }
    Capture capture = {0};
    for (DebugTarget *member = dvm_debug_service.targets; member; member = member->next)
    {
        if (member->migration_job == target->migration_job)
        {
            capture.member_count++;
        }
    }
    if (!capture.member_count || capture.member_count > UINT32_MAX)
    {
        return "cannot represent source residents";
    }
    capture.members = calloc(capture.member_count, sizeof(*capture.members));
    MigrationMember *fence = calloc(capture.member_count, sizeof(*fence));
    if (!capture.members || !fence)
    {
        free(capture.members);
        free(fence);
        return "cannot retain source member identities";
    }
    const char *failure = capture_members(&capture, target);
#ifdef DVM_TERMINAL_LAUNCH
    DvmPairedCut cut = {0};
    if (!failure)
    {
        failure = dvm_paired_ui_capture(target->process, &cut, &capture.ui_provider);
        if (capture.ui_provider)
        {
            select_member(&capture, &capture.members[0]);
            capture.ui_relay = cut.relay;
            capture.ui_document = cut.document;
            capture.ui_fresh = cut.fresh;
            if (!dvm_migration_source_object(&capture, cut.input, &capture.ui_input) ||
                !dvm_migration_source_object(&capture, cut.output, &capture.ui_output))
            {
                failure = "cannot encode the native presentation channels";
            }
        }
    }
#endif
    if (!failure && !enroll_roots(&capture))
    {
        failure = "unsupported object in source roots";
    }
    if (!failure && !encode(&capture, wire, abi))
    {
        failure = "cannot encode source values or address relocations";
    }
    if (!failure && !dvm_migration_grants_capture(&capture, &target->migration_grants))
    {
        failure = "cannot project source VFS capabilities";
    }
#ifdef DVM_TERMINAL_LAUNCH
    dvm_provider_release(capture.ui_provider);
#endif
    if (!failure)
    {
        for (size_t i = 0; i < capture.member_count; i++)
        {
            const DebugTarget *member = capture.members[i].target;
            fence[i] = (MigrationMember){member->pid, member->steps};
        }
        target->migration_members = fence;
        target->migration_member_count = capture.member_count;
        fence = NULL;
    }
    for (size_t i = 1; i < capture.member_count; i++)
    {
        fvm_port_sync_unlock(capture.members[i].target->wake);
    }
    for (size_t i = 0; i < capture.count; i++)
    {
        free(capture.objects[i].binding.data);
    }
    free(capture.objects);
    free(capture.images);
    free(capture.members);
    free(fence);
    return failure;
}
