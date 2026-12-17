/* Copyright (c) 2026 bhgv
 * EN: Read DefineFont, DefineFont2 and DefineFont3 glyphs from bounded offset tables.
 * RU: Разбор глифов DefineFont, DefineFont2 и DefineFont3 по таблицам смещений.
 */
#include "font.hpp"
#include "geometry.hpp"

namespace
{


/* EN: Decode outlines from adjacent offsets relative to the borrowed table start.
 * The final offset terminates the glyph data. Record work only on a complete font.
 * RU: Декодировать контуры между соседними смещениями от начала таблицы,
 * последнее смещение завершает данные глифов. Учесть объём после полного разбора. */
FVM_Result read_glyphs(const unsigned char *table, const fvm_detail::vector<size_t> &offsets,
    FVM_SWFTextResources &resources, FVM_SWFFont &out)
{
    size_t commands = 0;
    const size_t count = offsets.size() - 1;
    if (count > FVM_SWF_TEXT_GLYPH_COMMAND_LIMIT - resources.glyph_count)
    {
        return FVM_OUT_OF_MEMORY;
    }
    out.glyphs.resize(count);
    for (size_t index = 0; index < out.glyphs.size(); ++index)
    {
        if (offsets[index] > offsets[index + 1])
        {
            return FVM_INVALID_ARGUMENT;
        }
        size_t length = offsets[index + 1] - offsets[index];
        if (!length)
        {
            continue;
        }
        FVM_Result result = fvm_swf_read_glyph(table + offsets[index], length, out.glyphs[index]);
        if (result != FVM_OK)
        {
            return result;
        }
        size_t available = FVM_SWF_TEXT_GLYPH_COMMAND_LIMIT - resources.outline_commands - commands;
        if (out.glyphs[index].size() > available)
        {
            return FVM_OUT_OF_MEMORY;
        }
        commands += out.glyphs[index].size();
    }
    resources.glyph_count += count;
    resources.outline_commands += commands;
    return FVM_OK;
}


/* EN: Keep the code map and layout metrics after DefineFont2/3 shapes.
 * Validate each packed bounds rectangle and the complete kerning table.
 * RU: Сохранить таблицу кодов и метрики DefineFont2/3 после контуров,
 * включая прямоугольники глифов и таблицу кернинга. */
bool read_layout(FVM_SWFReader &reader, size_t glyph_count, FVM_SWFFont &font)
{
    const unsigned int code_bytes = (font.flags & FVM_SWF_FONT_WIDE_CODES) ? 2 : 1;
    font.codes.resize(glyph_count);
    for (size_t index = 0; index < glyph_count; ++index)
    {
        font.codes[index] = (unsigned int)reader.integer(code_bytes);
    }
    if (font.flags & FVM_SWF_FONT_HAS_LAYOUT)
    {
        font.ascent = reader.signed_integer16();
        font.descent = reader.signed_integer16();
        font.leading = reader.signed_integer16();
        font.advances.resize(glyph_count);
        for (size_t index = 0; index < glyph_count; ++index)
        {
            font.advances[index] = reader.signed_integer16();
        }
        font.bounds.resize(glyph_count);
        for (size_t index = 0; index < glyph_count; ++index)
        {
            if (!fvm_swf_read_rect(reader, font.bounds[index]))
            {
                return false;
            }
        }
        size_t pairs = (size_t)reader.integer(2);
        FVM_SWFReader boundary = reader;
        if (!boundary.skip(pairs * (2 * code_bytes + 2)) || !boundary.finished())
        {
            return false;
        }
        font.pairs.resize(pairs);
        for (size_t index = 0; index < pairs; ++index)
        {
            FVM_SWFFontPair &pair = font.pairs[index];
            pair.left = (unsigned int)reader.integer(code_bytes);
            pair.right = (unsigned int)reader.integer(code_bytes);
            pair.adjustment = reader.signed_integer16();
        }
    }
    return reader.finished();
}


/* EN: Consume one validated zone payload per glyph. Low two mask bits select
 * the axes. Keep rendering based on the unhinted outline.
 * RU: Проверить зоны каждого глифа. Два младших бита задают оси.
 * Отрисовка пока использует исходный контур. */
bool read_zones(FVM_SWFReader &reader, size_t glyphs)
{
    if (reader.integer(1) & FVM_SWF_FONT_HINT_RESERVED_MASK)
    {
        return false;
    }
    for (size_t index = 0; index < glyphs; ++index)
    {
        if (reader.integer(1) != FVM_SWF_FONT_ZONE_COUNT ||
            !reader.skip(FVM_SWF_FONT_ZONE_COUNT * FVM_SWF_FONT_ZONE_BYTES) ||
            (reader.integer(1) & FVM_SWF_FONT_ZONE_RESERVED_MASK))
        {
            return false;
        }
    }
    return reader.finished();
}
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result fvm_swf_read_font(const unsigned char *bytes, size_t size, unsigned int tag,
    FVM_SWFTextResources &resources, FVM_SWFFont &out)
{
    FVM_SWFReader reader(bytes, size);
    unsigned int id = (unsigned int)reader.integer(2);
    if (!reader.good() || !id)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool legacy = tag == FVM_SWF_TAG_DEFINE_FONT;
    unsigned int flags = 0;
    size_t glyph_count = 0;
    fvm_detail::string name;
    if (legacy)
    {
        if (reader.position() < size)
        {
            size_t first_offset = (size_t)reader.integer(FVM_SWF_NARROW_OFFSET_BYTES);
            if (!first_offset || first_offset % FVM_SWF_NARROW_OFFSET_BYTES)
            {
                return FVM_INVALID_ARGUMENT;
            }
            glyph_count = first_offset / FVM_SWF_NARROW_OFFSET_BYTES;
        }
    }
    else
    {
        flags = (unsigned int)reader.integer(1);
        reader.integer(1); /* Language code. */
        size_t name_bytes = (size_t)reader.integer(1);
        const size_t name_offset = reader.position();
        if (!reader.skip(name_bytes))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (name_bytes && bytes[name_offset + name_bytes - 1] == 0)
        {
            --name_bytes; /* Some exporters include a trailing terminator in the counted family. */
        }
        name = fvm_detail::string(reinterpret_cast<const char *>(bytes + name_offset), name_bytes);
        glyph_count = (size_t)reader.integer(2);
    }
    if (!reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }

    size_t table_start = legacy ? FVM_SWF_NARROW_OFFSET_BYTES : reader.position();
    size_t available = size - table_start;
    unsigned int width = (flags & FVM_SWF_FONT_WIDE_OFFSETS) ? FVM_SWF_WIDE_OFFSET_BYTES : FVM_SWF_NARROW_OFFSET_BYTES;
    size_t entries = glyph_count + (legacy ? 0 : 1);
    if (!glyph_count && !legacy && reader.finished() && !(flags & FVM_SWF_FONT_HAS_LAYOUT))
    {
        entries = 0; /* Some device-only fonts omit the empty table. */
    }
    if (entries > available / width)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<size_t> offsets(glyph_count + 1);
    FVM_SWFReader table(bytes + table_start, available);
    for (size_t index = 0; index < entries; ++index)
    {
        offsets[index] = (size_t)table.integer(width);
        if (offsets[index] < entries * width || offsets[index] > available)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (legacy)
    {
        offsets[glyph_count] = available;
    }
    FVM_SWFFont font;
    font.flags = flags;
    if (!legacy && (!table.skip(offsets[glyph_count] - table.position()) || !read_layout(table, glyph_count, font)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (offsets[0] != entries * width)
    {
        return FVM_INVALID_ARGUMENT;
    }

    FVM_Result result = read_glyphs(bytes + table_start, offsets, resources, font);
    if (result == FVM_OK)
    {
        font.id = id;
        font.tag = tag;
        font.name.swap(name);
        out.take(font);
    }
    return result;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result fvm_swf_read_font_info(const unsigned char *bytes, size_t size, unsigned int tag,
    const FVM_SWFTextResources &resources)
{
    FVM_SWFReader reader(bytes, size);
    unsigned int id = (unsigned int)reader.integer(2);
    fvm_detail::map<unsigned long, FVM_SWFFont>::const_iterator font = resources.fonts.find(id);
    if (font == resources.fonts.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_TAG_DEFINE_FONT_NAME)
    {
        fvm_detail::string full_name, copyright;
        return reader.string(full_name) && reader.string(copyright) && reader.finished() ?
            FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_TAG_DEFINE_FONT_ALIGN_ZONES)
    {
        return font->second.tag == FVM_SWF_TAG_DEFINE_FONT3 && read_zones(reader, font->second.glyphs.size())
            ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (font->second.tag != FVM_SWF_TAG_DEFINE_FONT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t name_bytes = (size_t)reader.integer(1);
    if (!reader.skip(name_bytes))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int flags = (unsigned int)reader.integer(1);
    if (tag == FVM_SWF_TAG_DEFINE_FONT_INFO2)
    {
        reader.integer(1); /* Language code. */
    }
    size_t codes = font->second.glyphs.size() * ((flags & FVM_SWF_FONT_INFO_WIDE_CODES) ? 2 : 1);
    return reader.skip(codes) && reader.finished() ? FVM_OK : FVM_INVALID_ARGUMENT;
}
