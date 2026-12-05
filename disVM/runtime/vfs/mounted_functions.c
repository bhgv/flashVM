/* Copyright (c) 2026 bhgv
 * EN: Discover and pin typed functions from one mounted Styx library.
 * RU: Найти и удержать типизированные функции одной смонтированной библиотеки Styx.
 */
#include "mounted_functions.h"
#include "scalar_files.h"
struct Type; /* Existing Dis frame descriptor used in managed_value.h declarations. */
#include "managed_value.h"
#include "close_worker.h"
#include "../../native/terminal/call_scope.h"
#include "../../native/terminal/call_record.h"
#include "../../native/terminal/scalar_verify.h"
#include "../../native/terminal/load_profile.h"
#include <string.h>


/* EN/RU: Read the complete bounded profile with a fresh, cancellable native handle.
 * Прочитать полный ограниченный профиль через новый нативный handle с отменой. */
static size_t mounted_profile(DVM_Provider *directory, const char *name, unsigned char *bytes, size_t capacity)
{
    DVM_CloseJob *close = dvm_close_prepare();
    DVM_VfsHandle reader = {0};
    if (!close || dvm_provider_open(directory, name, "r", &reader) != FVM_OK)
    {
        dvm_close_discard(close);
        return 0;
    }
    size_t result = 0, used = 0;
    while ((reader.native_flags & DVM_VFS_CANCEL_DATA) && used < capacity)
    {
        DVM_IoResult got = dvm_vfs_read_chunk(&reader, bytes + used, capacity - used);
        if (got.status != FVM_OK || !(got.flags & DVM_IO_PREFIX) ||
            (got.flags & DVM_IO_UNCERTAIN) || got.count > capacity - used)
        {
            break;
        }
        used += got.count;
        if (!got.count || got.stop == DVM_IO_EOF)
        {
            result = used < capacity ? used : 0;
            break;
        }
    }
    dvm_close_submit_resource(close, &reader);
    return result;
}


/* EN/RU: Capture every requested function on one verified directory generation.
 * Захватить все запрошенные функции из одного проверенного поколения каталога. */
DVM_ScalarFiles *dvm_mounted_functions(DVM_ResourcePlan *plan, const ScalarImport *imports, size_t count, int *channel_mismatch)
{
    FVM_FileInfo info;
    if (!count || dvm_provider_info(plan->provider, plan->relative, &info) != FVM_OK ||
        !info.directory || !(info.mode & 0444) || !(info.mode & 0111))
    {
        return NULL;
    }
    DVM_Provider *directory = dvm_provider_capture(plan->provider, plan->relative);
    if (!directory)
    {
        return NULL;
    }
    unsigned char profile[STYX_MOUNTED_EXPORT_LIMIT * STYX_SHAPED_OFFER_MAX + 1];
    size_t size = mounted_profile(directory, ".interface", profile, sizeof(profile));
    FVM_FileInfo delta;
    int field_deltas = size && dvm_provider_info(directory, STYX_MANAGED_DELTA_FILE, &delta) == FVM_OK &&
        !delta.directory && (delta.mode & 0444);
    unsigned long graph_tag = STYX_MANAGED_GRAPH_TAG;
    int read_graph_marker = 0;
    int channel_protocol = 0; /* Unknown, accepted positive, or incompatible negative. */
    DVM_ScalarFiles *head = NULL;
    DVM_ScalarFiles **tail = &head;
    unsigned matched = 0;
    for (size_t i = 0; i < count; i++)
    {
        const char *name = imports[i].name;
        int caller = 0, explicit_end = 0;
        StyxCallShape shape;
        uint32_t signature = imports[i].signature;
        unsigned bit = !strchr(name, '/') && strcmp(name, ".") && strcmp(name, "..") && strcmp(name, ".interface") ?
            styxscalar_profile_match_protocol(profile, size, name, signature, &caller, &shape, &explicit_end) : 0;
        const StyxCallShape *local = &imports[i].shape;
        int shape_conflict = bit && shape.arguments[0] && local->arguments[0] &&
            (strcmp(shape.arguments, local->arguments) || strcmp(shape.result, local->result));
        int dynamic = !styxloadedrequest(signature);
        size_t arguments = 0, result = 0;
        unsigned long ref_profile = 0;
        if (dynamic && bit)
        {
            ref_profile = styxshaperef(&shape, &result);
            int managed = explicit_end == STYX_CALL_RECORD_FRAMING;
            if (!local->arguments[0] || (managed ?
                !dvm_styx_value_shape_supported(shape.arguments) || !dvm_styx_value_shape_supported(shape.result) ||
                    !dvm_styx_channel_shape_supported(&shape) :
                !ref_profile && !styxshapecells(&shape, &arguments, &result)))
            {
                bit = 0;
            }
        }
        int channels = bit && (strchr(shape.arguments, 'c') || strchr(shape.result, 'c'));
        if (channels && !channel_protocol)
        {
            unsigned char marker[sizeof(STYX_CHANNEL_PROFILE)];
            size_t length = mounted_profile(directory, STYX_CHANNEL_PROFILE_FILE, marker, sizeof(marker));
            channel_protocol = -1;
            if (length == sizeof(marker) - 1)
            {
                if (!memcmp(marker, STYX_CHANNEL_LIVE_PROFILE, length))
                {
                    channel_protocol = 3;
                }
                else if (!memcmp(marker, STYX_CHANNEL_SCOPED_PROFILE, length))
                {
                    channel_protocol = 2;
                }
                else if (!memcmp(marker, STYX_CHANNEL_PROFILE, length))
                {
                    channel_protocol = 1;
                }
            }
        }
        if (channels && channel_protocol < 0)
        {
            *channel_mismatch = 1;
            bit = 0;
        }
        unsigned long managed_tag = bit && field_deltas && explicit_end == STYX_CALL_RECORD_FRAMING &&
            (strpbrk(shape.arguments, "rhc") || strpbrk(shape.result, "rhc")) ?
            styxmanaged_capability(delta.length.high, delta.length.low) : STYX_MANAGED_REQUEST_TAG;
        if (bit && explicit_end == STYX_CALL_RECORD_FRAMING)
        {
            int table = strchr(shape.arguments, 'h') || strchr(shape.result, 'h');
            int needs_graph = table || strchr(shape.result, 'c') || styxmanaged_graph_required(shape.arguments);
            int direct_ref_result = !caller && strchr(shape.result, 'r');
            /* EN: A direct mounted owner can accept value graphs without reverse resources.
             * RU: Прямой владелец может принимать графы значений без встречных ресурсов. */
            if (needs_graph && (managed_tag != STYX_MANAGED_GRAPH_TAG || (channels && !caller)))
            {
                bit = 0;
            }
            else if (managed_tag == STYX_MANAGED_GRAPH_TAG && (needs_graph || caller || direct_ref_result))
            {
                if (!read_graph_marker)
                {
                    unsigned char marker[sizeof(STYX_MANAGED_POSITION_GRAPH_MARKER)];
                    size_t length = mounted_profile(directory, STYX_MANAGED_DELTA_FILE, marker, sizeof(marker));
                    if (length == sizeof(marker) - 1 &&
                        !memcmp(marker, STYX_MANAGED_POSITION_GRAPH_MARKER, length))
                    {
                        graph_tag = STYX_MANAGED_POSITION_GRAPH_TAG;
                    }
                    else if (length == sizeof(marker) - 1 &&
                        !memcmp(marker, STYX_MANAGED_SPARSE_GRAPH_MARKER, length))
                    {
                        graph_tag = STYX_MANAGED_SPARSE_GRAPH_TAG;
                    }
                    read_graph_marker = 1;
                }
                if ((table || (!caller && needs_graph)) && graph_tag != STYX_MANAGED_POSITION_GRAPH_TAG)
                {
                    bit = 0;
                }
                managed_tag = needs_graph || (direct_ref_result && graph_tag == STYX_MANAGED_POSITION_GRAPH_TAG) ?
                    graph_tag : !caller ? STYX_MANAGED_REQUEST_TAG :
                    graph_tag == STYX_MANAGED_POSITION_GRAPH_TAG ? STYX_MANAGED_POSITION_FLAT_TAG : STYX_MANAGED_WIDE_REFS_TAG;
            }
            else if (!needs_graph && !caller && managed_tag == STYX_MANAGED_GRAPH_TAG)
            {
                managed_tag = STYX_MANAGED_REQUEST_TAG;
            }
        }
        if (!bit || (bit & matched) || shape_conflict || !(*tail = dvm_scalar_function_files(directory, name)))
        {
            dvm_scalar_files_release(head);
            head = NULL;
            break;
        }
        DVM_CallerBinding binding;
        if (dynamic && caller && !dvm_provider_caller_binding((*tail)->request, &binding))
        {
            dvm_scalar_files_release(head);
            head = NULL;
            break;
        }
        (*tail)->signature = signature;
        (*tail)->caller = caller;
        (*tail)->live_fields = channels && channel_protocol > 1 ? channel_protocol - 1 : 0;
        (*tail)->explicit_end = explicit_end;
        (*tail)->managed_tag = managed_tag;
        (*tail)->dynamic = dynamic;
        (*tail)->ref_profile = ref_profile;
        (*tail)->result_cells = result;
        (*tail)->shape = local->arguments[0] && shape.arguments[0] ? *local : shape;
        matched |= bit;
        tail = &(*tail)->next;
    }
    dvm_provider_release(directory);
    return head;
}
