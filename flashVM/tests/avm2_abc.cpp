/* Copyright (c) 2026 bhgv
 * EN: Verify bounded ABC inspection through standalone and SWF inputs.
 * RU: Проверить чтение ABC отдельно и в пределах тегов SWF.
 */
#include "../src/avm2/abc.hpp"
#include "flashvm/swf.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{

/* EN: One script initializer containing AVM2 returnvoid.
 * RU: Один инициализатор скрипта с инструкцией returnvoid AVM2. */
const unsigned char program[] = {
    16, 0, 46, 0,             /* ABC version 46.16. */
    0, 0, 0, 0, 0, 0, 0,     /* Empty constant pools. */
    1, 0, 0, 0, 0,           /* One method with no parameters. */
    0, 0,                    /* No metadata or classes. */
    1, 0, 0,                 /* One script with method zero and no traits. */
    1, 0, 1, 1, 0, 1, 1, 0x47, 0, 0 /* One body with no exceptions or traits. */
};


/* EN: Embed count bytes of ABC in a SWF9 tag, then return the inspection result.
 * RU: Вложить count байтов ABC в тег SWF9 и вернуть результат проверки. */
FVM_Result inspect(unsigned int code, unsigned char attributes, unsigned char flags, size_t count)
{
    const unsigned char header[] = {
        'F', 'W', 'S', 9, 0, 0, 0, 0, 8, 0, 0, 12, 1, 0,
        0x44, 0x11, attributes, 0, 0, 0
    };
    std::vector<unsigned char> swf(header, header + sizeof(header));
    const unsigned int size = static_cast<unsigned int>(count) + (code == 82 ? 6 : 0);
    const unsigned int tag = (code << 6) | size;
    swf.push_back(static_cast<unsigned char>(tag));
    swf.push_back(static_cast<unsigned char>(tag >> 8));
    if (code == 82)
    {
        const unsigned char prefix[] = {flags, 0, 0, 0, 'x', 0};
        swf.insert(swf.end(), prefix, prefix + sizeof(prefix));
    }
    swf.insert(swf.end(), program, program + count);
    const unsigned char end[] = {0x40, 0, 0, 0};
    swf.insert(swf.end(), end, end + sizeof(end));
    swf[4] = static_cast<unsigned char>(swf.size());
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    return fvm_swf_inspect(&swf[0], swf.size(), &info);
}

}


/* EN: Require complete spans and distinguish malformed ABC from unsupported execution.
 * RU: Проверить полные диапазоны и различие повреждённого ABC и недоступного исполнения. */
int main()
{
    FVM_ABCLayout layout;
    if (fvm_abc_read(program, sizeof(program), layout) != FVM_OK ||
        layout.script_count != 1 || layout.body_count != 1 ||
        layout.scripts != 19 || layout.bodies != 22)
    {
        std::fputs("ABC table offsets did not match the initializer\n", stderr);
        return EXIT_FAILURE;
    }
    for (size_t size = 0; size < sizeof(program); ++size)
    {
        if (fvm_abc_read(program, size, layout) != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Accepted a truncated ABC of %lu bytes\n", static_cast<unsigned long>(size));
            return EXIT_FAILURE;
        }
    }
    const unsigned char bad_count[] = {16, 0, 46, 0, 0xff, 0xff, 0xff, 0xff, 0x04};
    if (fvm_abc_read(bad_count, sizeof(bad_count), layout) != FVM_INVALID_ARGUMENT ||
        inspect(82, 8, 1, sizeof(program)) != FVM_UNSUPPORTED ||
        inspect(72, 8, 0, sizeof(program)) != FVM_UNSUPPORTED ||
        inspect(82, 8, 1, sizeof(program) - 1) != FVM_INVALID_ARGUMENT ||
        inspect(82, 8, 2, sizeof(program)) != FVM_INVALID_ARGUMENT ||
        inspect(82, 0, 1, sizeof(program)) != FVM_INVALID_ARGUMENT)
    {
        std::fputs("Incorrect ABC or SWF admission result\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
