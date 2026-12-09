/* Copyright (c) 2026 bhgv
 * EN: Verify bounded ABC inspection through standalone and SWF inputs.
 * RU: Проверить чтение ABC отдельно и в пределах тегов SWF.
 */
#include "../src/avm2/abc.hpp"
#include "../src/swf/document.hpp"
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
FVM_Result inspect(unsigned int code, unsigned char attributes, unsigned char flags, size_t count,
                   const unsigned char *symbols = 0, size_t symbol_size = 0)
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
    if (symbols)
    {
        const unsigned int symbol_tag = (FVM_SWF_TAG_SYMBOL_CLASS << 6) | static_cast<unsigned int>(symbol_size);
        swf.push_back(static_cast<unsigned char>(symbol_tag));
        swf.push_back(static_cast<unsigned char>(symbol_tag >> 8));
        swf.insert(swf.end(), symbols, symbols + symbol_size);
    }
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
        layout.method_count != 1 || layout.script_count != 1 || layout.body_count != 1 ||
        layout.scripts != 19 || layout.bodies != 22)
    {
        std::fputs("ABC table offsets did not match the initializer\n", stderr);
        return EXIT_FAILURE;
    }
    size_t script_offset = layout.scripts;
    unsigned long initializer = 99;
    size_t body_offset = layout.bodies;
    FVM_ABCBody body;
    if (fvm_abc_read_script(program, sizeof(program), layout.method_count, script_offset, initializer) != FVM_OK ||
        initializer != 0 || script_offset != layout.bodies - 1 ||
        fvm_abc_read_body(program, sizeof(program), layout.method_count, body_offset, body) != FVM_OK ||
        body_offset != sizeof(program) || body.method != initializer || body.max_stack != 1 || body.local_count != 1 ||
        body.initial_scope != 0 || body.max_scope != 1 || body.code_size != 1 || body.code != program + 28 ||
        body.code[0] != 0x47)
    {
        std::fputs("Could not read the initializer and its method body\n", stderr);
        return EXIT_FAILURE;
    }
    body_offset = layout.bodies;
    script_offset = layout.scripts;
    if (fvm_abc_read_body(program, sizeof(program) - 1, layout.method_count, body_offset, body) != FVM_INVALID_ARGUMENT ||
        body_offset != layout.bodies || body.code != program + 28 ||
        fvm_abc_read_script(program, layout.scripts + 1, layout.method_count, script_offset, initializer) !=
            FVM_INVALID_ARGUMENT ||
        script_offset != layout.scripts || initializer != 0)
    {
        std::fputs("Failed record reads changed the result or offset\n", stderr);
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
    const unsigned char symbols[] = {2, 0, 0, 0, 'd', 'e', 'm', 'o', '.', 'M', 0, 4, 0, 'S', 0};
    FVM_SWFDocument document;
    if (fvm_swf_document_tag(FVM_SWF_TAG_SYMBOL_CLASS, 9, symbols, sizeof(symbols), true, document) != FVM_INVALID_ARGUMENT ||
        fvm_swf_symbol_classes(symbols, sizeof(symbols) - 1, document) != FVM_INVALID_ARGUMENT ||
        document.root_class ||
        fvm_swf_symbol_classes(symbols, sizeof(symbols), document) != FVM_OK ||
        !document.root_class || std::strcmp(document.root_class, "demo.M") != 0 ||
        inspect(82, 8, 1, sizeof(program), symbols, sizeof(symbols)) != FVM_UNSUPPORTED ||
        inspect(82, 8, 1, sizeof(program), symbols, sizeof(symbols) - 1) != FVM_INVALID_ARGUMENT)
    {
        std::fputs("Incorrect SymbolClass parsing or SWF admission result\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
