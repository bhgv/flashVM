/* Copyright (c) 2026 bhgv
 * EN: Resolve packaged standard headers from immutable runtime bytes.
 * RU: Разрешать стандартные заголовки из неизменяемых байтов рантайма.
 */
#include "compiler_limbo.h"
#include "../../tools/limbo-bootstrap/host/workspace_io.h"
#include <string.h>

typedef struct CompilerHeader
{
    const char *name; /* Basename under the compiler's virtual SDK directory. */
    size_t offset;   /* First byte within the packed header image. */
    size_t size;     /* Exact byte length. */
} CompilerHeader;

#include "compiler-sdk.inc"


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
uint32_t dvm_compiler_sdk_read(const char *path, unsigned char *data)
{
    const char prefix[] = LIMBO_WORKSPACE_SDK "/";
    if (strncmp(path, prefix, sizeof(prefix) - 1))
    {
        return LIMBO_WORKSPACE_ABSENT;
    }
    const char *name = path + sizeof(prefix) - 1;
    size_t first = 0, end = sizeof(compiler_sdk_headers) / sizeof(*compiler_sdk_headers);
    while (first < end)
    {
        size_t mid = first + (end - first) / 2;
        const CompilerHeader *header = &compiler_sdk_headers[mid];
        int order = strcmp(name, header->name);
        if (!order)
        {
            if (header->size > LIMBO_WORKSPACE_FILE)
            {
                return LIMBO_WORKSPACE_LIMIT;
            }
            memcpy(data, compiler_sdk_bytes + header->offset, header->size);
            return (uint32_t)header->size;
        }
        if (order < 0)
        {
            end = mid;
        }
        else
        {
            first = mid + 1;
        }
    }
    return LIMBO_WORKSPACE_ABSENT;
}
