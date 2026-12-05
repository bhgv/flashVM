/* Copyright (c) 2026 bhgv
 * EN: Borrow the exact original Dis code under a retained interpreter boundary.
 * RU: Заимствовать точный исходный код Dis на удержанной границе интерпретатора.
 */
#include "lib9.h"
#include "interp.h"
#include "internal.h"
#include "frames.h"
#include "migration_source.h"
#include "migration/state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int dvm_migration_source_enabled;

/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_migration_source_image(Module *module, const unsigned char *image, size_t size)
{
    unsigned char *copy = malloc(size);
    if (copy)
    {
        memcpy(copy, image, size);
        module->migration_image = copy;
        module->migration_size = size;
    }
}


/* EN/RU: See migration_source.h. Borrow the top frame under the owner's debug gate.
 * См. migration_source.h. Заимствовать верхний кадр под шлюзом отладки владельца. */
int dvm_debug_migration_stack_ready(const DebugTarget *target)
{
    DebugFrame frame;
    if (!target->boundary || !dvm_debug_frame(target, 0, &frame))
    {
        return 0;
    }
    uintptr_t begin = (uintptr_t)frame.data;
    uintptr_t end = (uintptr_t)target->registers.SP;
    return end >= begin && end - begin == (size_t)frame.type->size;
}


/* EN: Locate the first frame holding the same instance without exporting its address.
 * RU: Найти первый кадр с тем же экземпляром без выдачи его адреса. */
static unsigned instance_index(const DebugTarget *target, unsigned depth, Modlink *instance)
{
    for (unsigned index = 0; index < depth; index++)
    {
        DebugFrame frame;
        if (dvm_debug_frame(target, index, &frame) && frame.module == instance)
        {
            return index;
        }
    }
    return depth;
}


/* EN: Materialize once per stop, then return small, stable slices to the private client.
 * RU: Снять состояние один раз на остановку, затем выдавать неизменные срезы. */
static void snapshot(DebugTarget *target, const char *command, char *output, size_t capacity)
{
    int pid;
    char extra;
    unsigned long long offset;
    unsigned count;
    if (sscanf(command, "migration-state %d %llu %u %c", &pid, &offset, &count, &extra) == 3)
    {
        if (!target->migration_state || !count || count > 1024 ||
            offset > target->migration_length || count > target->migration_length - offset)
        {
            snprintf(output, capacity, "{\"ok\":false,\"error\":\"invalid snapshot range\"}\n");
            return;
        }
        static const char digits[] = "0123456789abcdef";
        char hex[2049];
        for (unsigned i = 0; i < count; i++)
        {
            unsigned byte = target->migration_state[offset + i];
            hex[i * 2] = digits[byte >> 4];
            hex[i * 2 + 1] = digits[byte & 15];
        }
        hex[count * 2] = 0;
        snprintf(output, capacity, "{\"ok\":true,\"sequence\":%lu,\"hex\":\"%s\"}\n", target->steps, hex);
        return;
    }
    if (sscanf(command, "migration-state %d %c", &pid, &extra) != 1)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"invalid snapshot request\"}\n");
        return;
    }
    if (!target->migration_state)
    {
        MigrationBytes snapshot = {0};
        const char *failure = dvm_migration_capture(target, &snapshot);
        if (failure)
        {
            snprintf(output, capacity, "{\"ok\":false,\"error\":\"%s\",\"opcode\":%u}\n",
                failure, target->migration.opcode);
            free(snapshot.data);
            return;
        }
        target->migration_state = snapshot.data;
        target->migration_length = snapshot.size;
    }
    snprintf(output, capacity, "{\"ok\":true,\"sequence\":%lu,\"bytes\":%zu}\n",
        target->steps, target->migration_length);
}


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_migration_source_inspect(DebugTarget *target, const char *command,
    char *output, size_t capacity)
{
    if (dvm_migration_source_enabled && !strncmp(command, "migration-state ", 16) &&
        target->migration.failure)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"%s\",\"opcode\":%u}\n",
            target->migration.failure, target->migration.opcode);
        return;
    }
    if (!dvm_migration_source_enabled || !target->boundary || target->fault ||
        !__atomic_load_n(&target->interpreter_only, __ATOMIC_ACQUIRE))
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"migration source requires a retained interpreter boundary\"}\n");
        return;
    }
    if (!strncmp(command, "migration-state ", 16))
    {
        snapshot(target, command, output, capacity);
        return;
    }
    DebugFrame frame;
    int pid;
    char extra;
    unsigned index;
    unsigned long long offset;
    unsigned count;
    int read = !strncmp(command, "migration-code ", 15);
    int found = read ? sscanf(command, "migration-code %d %u %llu %u %c", &pid, &index, &offset, &count, &extra) == 4 :
        sscanf(command, "migration-frame %d %u %c", &pid, &index, &extra) == 2;
    if (!found || !dvm_debug_frame(target, index, &frame))
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"invalid migration frame\"}\n");
        return;
    }
    Module *module = frame.module->m;
    DVM_DiagnosticLocation location;
    dvm_diagnostic_location_copy(&location, frame.module, frame.pc);
    if (!(location.flags & DVM_LOCATION_VALID) || !module->migration_image)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"original Dis image unavailable\"}\n");
        return;
    }
    if (!read)
    {
        snprintf(output, capacity,
            "{\"ok\":true,\"sequence\":%lu,\"frame\":%u,\"instance\":%u,\"pc\":%d,\"instructions\":%d,\"bytes\":%d,\"image_bytes\":%zu}\n",
            target->steps, index, instance_index(target, index, frame.module), location.next_pc,
            location.nprog, frame.type->size, module->migration_size);
        return;
    }
    char hex[2049];
    if (!count || count > 1024 || offset > module->migration_size || count > module->migration_size - offset)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"invalid migration image range\"}\n");
        return;
    }
    static const char digits[] = "0123456789abcdef";
    for (unsigned at = 0; at < count; at++)
    {
        unsigned value = module->migration_image[offset + at];
        hex[at * 2] = digits[value >> 4];
        hex[at * 2 + 1] = digits[value & 15];
    }
    hex[count * 2] = 0;
    snprintf(output, capacity, "{\"ok\":true,\"sequence\":%lu,\"hex\":\"%s\"}\n", target->steps, hex);
}
