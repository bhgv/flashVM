/* Copyright (c) 2026 bhgv
 * EN: Read copied debugger filenames without opening files or accessing another heap.
 * RU: Читать скопированные имена отладчика без открытия файлов или доступа к другой куче.
 */
#include "preview_abc_sources.hpp"
#include "../../../../common/debug/abc_source.h"
#include "../../avm2/domain_resource.hpp"
#include "../../avm2/movie_security.hpp"
#include <cstring>

namespace
{

/* EN: Decode one lowercase ASCII hexadecimal digit or return -1.
 * RU: Декодировать строчную цифру hex ASCII либо вернуть -1. */
int nibble(unsigned char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}


/* EN: Decode a borrowed path field and reject terminators or newline characters.
 * RU: Декодировать заимствованное поле пути и отклонить нули и переводы строки. */
bool read_path(const unsigned char *data, size_t size, fvm_detail::string &out)
{
    if (!size || size % 2 || size >= 8192)
    {
        return false;
    }
    char decoded[4096];
    for (size_t i = 0; i < size; i += 2)
    {
        const int hi = nibble(data[i]);
        const int lo = nibble(data[i + 1]);
        if (hi < 0 || lo < 0)
        {
            return false;
        }
        const char byte = static_cast<char>(hi * 16 + lo);
        if (!byte || byte == '\r' || byte == '\n')
        {
            return false;
        }
        decoded[i / 2] = byte;
    }
    out = fvm_detail::string(decoded, size / 2);
    return true;
}
}


/* EN/RU: See preview_abc_sources.hpp. / См. preview_abc_sources.hpp. */
int FVM_AbcPreviewSources::read(const fvm_detail::vector<unsigned char> &symbols)
{
    size_t cursor = sizeof(FVM_ABC_SOURCE_INDEX) - 1;
    if (symbols.size() < cursor || std::memcmp(symbols.begin(), FVM_ABC_SOURCE_INDEX, cursor))
    {
        return 0;
    }
    while (cursor < symbols.size())
    {
        const unsigned char *row = symbols.begin() + cursor;
        const unsigned char *end = static_cast<const unsigned char *>(
            std::memchr(row, '\n', symbols.size() - cursor));
        const unsigned char *space = end ? static_cast<const unsigned char *>(std::memchr(row, ' ', end - row)) : 0;
        fvm_detail::string name;
        if (!space || paths.size() == FVM_ABC_SOURCE_UNITS || (end - (space + 1)) % 2 ||
            !read_path(row, space - row, name))
        {
            return -1;
        }
        if (paths.empty())
        {
            name = FVM_ABC_IDE_SOURCE;
        }
        if (unit(name.c_str(), name.size()))
        {
            return -1;
        }
        paths.push_back(name);
        cursor = static_cast<size_t>(end - symbols.begin()) + 1;
    }
    return paths.empty() ? -1 : 1;
}


/* EN/RU: See preview_abc_sources.hpp. / См. preview_abc_sources.hpp. */
const char *FVM_AbcPreviewSources::path(unsigned long index) const
{
    return index && index <= paths.size() ? paths[index - 1].c_str() : 0;
}


/* EN/RU: See preview_abc_sources.hpp. / См. preview_abc_sources.hpp. */
unsigned long FVM_AbcPreviewSources::unit(const char *source, size_t size) const
{
    for (size_t i = 0; i < paths.size(); ++i)
    {
        if (paths[i].size() == size && !std::memcmp(paths[i].c_str(), source, size))
        {
            return i + 1;
        }
    }
    return 0;
}


/* EN/RU: See preview_abc_sources.hpp. / См. preview_abc_sources.hpp. */
bool fvm_preview_has_abc_line(FVM_Object *root, const char *path, unsigned long line)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2::display_security_movie(root));
    if (!movie)
    {
        return false;
    }
    const size_t size = std::strlen(path);
    for (size_t i = 0; i < movie->source_locations.size(); ++i)
    {
        const fvm_avm2::SourceLocation &location = movie->source_locations[i];
        if (location.line == line && fvm_value_string_size(&location.file) == size &&
            !std::memcmp(location.file.string, path, size))
        {
            return true;
        }
    }
    return false;
}
