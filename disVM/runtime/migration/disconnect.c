/* Copyright (c) 2026 bhgv
 * EN: Encode and validate a disconnect policy in the native DisVM launch record.
 * RU: Кодировать и проверять режим обрыва в нативной записи запуска DisVM.
 */
#include "state.h"
#include "disconnect.h"
#include "dis_upload.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>


/* EN: Accept decimal seconds in the borrowed span, or an empty optional suffix. Return zero on overflow or syntax error.
 * RU: Принять секунды в заимствованном десятичном поле или пустой суффикс. Ноль при переполнении или ошибке синтаксиса. */
static int parse_suffix(const char *text, size_t size, DVM_MigrationDisconnect *policy)
{
    *policy = (DVM_MigrationDisconnect){0};
    if (!size)
    {
        return 1;
    }
    if (*text++ != ' ' || size < 2 || size > 11)
    {
        return 0;
    }
    uint64_t value = 0;
    for (size_t i = 0; i < size - 1; i++)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return 0;
        }
        value = value * 10U + (unsigned)(text[i] - '0');
    }
    if (value > UINT32_MAX)
    {
        return 0;
    }
    *policy = (DVM_MigrationDisconnect){.seconds = (uint32_t)value, .stop = 1};
    return 1;
}


/* EN/RU: See disconnect.h. / См. disconnect.h. */
int dvm_migration_target(const char *text, char *name, size_t capacity, DVM_MigrationDisconnect *policy)
{
    size_t length = strcspn(text, " ");
    if (!length || length >= capacity || !parse_suffix(text + length, strlen(text + length), policy))
    {
        return 0;
    }
    memcpy(name, text, length);
    name[length] = 0;
    return styxdisuploadname(name);
}


/* EN/RU: See disconnect.h. / См. disconnect.h. */
size_t dvm_migration_source_payload(char *buffer, const DVM_MigrationDisconnect *policy)
{
    if (!policy->stop)
    {
        memcpy(buffer, DVM_MIGRATION_SOURCE, sizeof(DVM_MIGRATION_SOURCE));
        return sizeof(DVM_MIGRATION_SOURCE) - 1;
    }
    return (size_t)snprintf(buffer, DVM_MIGRATION_SOURCE_CAPACITY,
        DVM_MIGRATION_SOURCE " %" PRIu32, policy->seconds);
}


/* EN/RU: See disconnect.h. / См. disconnect.h. */
int dvm_migration_source_policy(const void *bytes, size_t size, DVM_MigrationDisconnect *policy)
{
    size_t prefix = sizeof(DVM_MIGRATION_SOURCE) - 1;
    return size >= prefix && !memcmp(bytes, DVM_MIGRATION_SOURCE, prefix) &&
        parse_suffix((const char *)bytes + prefix, size - prefix, policy);
}
