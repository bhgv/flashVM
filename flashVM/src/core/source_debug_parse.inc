/* Copyright (c) 2026 bhgv
 * EN: Match the SWF association and parse its SWD records and source labels.
 * RU: Сверять связь со SWF и разбирать записи и имена исходников SWD.
 */

/* Find exactly one root DebugID in the canonical SWF tag stream. */
const unsigned char *debug_id(const fvm_detail::vector<unsigned char> &swf)
{
    if (swf.size() <= FVM_SWF_PREFIX_BYTES)
    {
        throw FVM_INVALID_ARGUMENT;
    }
    unsigned int bits = swf[FVM_SWF_PREFIX_BYTES] >> FVM_SWF_RECT_WIDTH_SHIFT;
    size_t at =
        FVM_SWF_PREFIX_BYTES +
        (FVM_SWF_RECT_WIDTH_BITS + FVM_SWF_RECT_COORDINATES * bits + FVM_SWF_BYTE_BITS - 1) / FVM_SWF_BYTE_BITS +
        FVM_SWF_FRAME_FIELDS_BYTES;
    const unsigned char *id = 0;
    while (at < swf.size())
    {


        Reader in(swf.begin() + at, swf.size() - at);
        unsigned long tag = in.number(FVM_SWF_TAG_HEADER_BYTES);
        size_t length = (size_t)(tag & FVM_SWF_TAG_LENGTH_MASK);
        unsigned int code = (unsigned int)(tag >> FVM_SWF_TAG_CODE_SHIFT);
        if (length == FVM_SWF_TAG_LENGTH_MASK)
        {
            length = (size_t)in.number(FVM_SWF_LONG_LENGTH_BYTES);
        }
        in.require(length);
        at += in.at;
        if (code == FVM_SWF_TAG_DEBUG_ID)
        {
            if (id || length != FVM_SWF_DEBUG_ID_BYTES)
            {
                throw FVM_INVALID_ARGUMENT;
            }
            id = swf.begin() + at;
        }
        at += length;
        if (code == FVM_SWF_TAG_END)
        {
            break;
        }
    }
    if (!id)
    {
        throw FVM_NOT_FOUND;
    }
    return id;
}


/* Resolve a declared module without silently accepting dangling line references. */
const Module *module(const FVM_DebugSymbols &s, unsigned long id)
{
    fvm_detail::map<unsigned long, size_t>::const_iterator found = s.module_index.find(id);
    return found == s.module_index.end() ? 0 : &s.modules[found->second];
}


/* Return an exact one-based source line, recognizing CRLF, CR and LF. */
bool line_text(const Module &m, unsigned long line, const char *&out, size_t &size)
{
    if (!line)
    {
        return false;
    }
    size_t at = 0;
    unsigned long current = 1;
    while (current < line && at < m.text.size())
    {
        unsigned char c = (unsigned char)m.text[at++];
        if (c == '\r')
        {
            if (at < m.text.size() && m.text[at] == '\n')
            {
                ++at;
            }
            ++current;
        }
        else if (c == '\n')
        {
            ++current;
        }
    }
    if (current != line)
    {
        return false;
    }
    size_t end = at;
    while (end < m.text.size() && m.text[end] != '\r' && m.text[end] != '\n')
    {
        ++end;
    }
    out = m.text.data() + at;
    size = end - at;
    return true;
}


/* Parse independently of record order, then validate all associations before publishing. */
void parse(FVM_DebugSymbols &s, const void *raw, size_t size, const unsigned char *expected)
{


    Reader in(raw, size);
    in.require(FVM_SWD_HEADER_BYTES);
    if (in.p[0] != 'F' || in.p[1] != 'W' || in.p[2] != 'D')
    {
        throw FVM_INVALID_ARGUMENT;
    }
    if (in.p[FVM_SWD_VERSION_INDEX] < FVM_SWD_MIN_VERSION || in.p[FVM_SWD_VERSION_INDEX] > FVM_SWD_MAX_VERSION)
    {
        throw FVM_UNSUPPORTED;
    }
    in.at = FVM_SWD_HEADER_BYTES;
    bool has_id = false, ended = false;
    unsigned long records = 0;
    while (in.at < in.size)
    {
        if (++records > FVM_SWD_MAX_RECORDS)
        {
            throw FVM_UNSUPPORTED;
        }
        unsigned long tag = in.number(FVM_SWD_U32_BYTES);
        if (tag == FVM_SWD_END)
        {
            ended = true;
            break;
        }
        if (tag == FVM_SWD_ID)
        {
            in.require(FVM_SWF_DEBUG_ID_BYTES);
            if (has_id || std::memcmp(in.p + in.at, expected, FVM_SWF_DEBUG_ID_BYTES))
            {
                throw FVM_INVALID_ARGUMENT;
            }
            has_id = true;
            in.at += FVM_SWF_DEBUG_ID_BYTES;
        }
        else if (tag == FVM_SWD_SCRIPT)
        {
            Module m;
            m.id = in.number(FVM_SWD_U32_BYTES);
            in.number(FVM_SWD_U32_BYTES);
            m.name = in.string();
            m.text = in.string();
            if (module(s, m.id))
            {
                throw FVM_INVALID_ARGUMENT;
            }
            for (size_t i = 0; i < m.text.size(); ++i)
            {
                if (m.text[i] == '\r')
                {
                    if (i + 1 < m.text.size() && m.text[i + 1] == '\n')
                    {
                        ++i;
                    }
                    ++m.lines;
                }
                else if (m.text[i] == '\n')
                {
                    ++m.lines;
                }
            }
            s.module_index[m.id] = s.modules.size();
            s.modules.push_back(m);
        }
        else if (tag == FVM_SWD_OFFSET)
        {
            Line l;
            l.module = in.number(FVM_SWD_U32_BYTES);
            l.line = in.number(FVM_SWD_U32_BYTES);
            l.offset = in.number(FVM_SWD_U32_BYTES);
            l.breakpoint = false;
            l.breakpoint_first = false;
            if (l.offset >= s.swf.size() || !l.line)
            {
                throw FVM_INVALID_ARGUMENT;
            }
            s.lines.push_back(l);
        }
        else if (tag == FVM_SWD_BREAKPOINT)
        {
            if (in.number(FVM_SWD_U32_BYTES) >= s.swf.size())
            {
                throw FVM_INVALID_ARGUMENT;
            }
        }
        else if (tag == FVM_SWD_REGISTERS)
        {
            unsigned long offset = in.number(FVM_SWD_U32_BYTES);
            unsigned int count = (unsigned int)in.number(FVM_SWD_U8_BYTES);
            if (offset >= s.swf.size() || count > FVM_SWD_MAX_RECORDS - s.registers.size())
            {
                throw FVM_INVALID_ARGUMENT;
            }
            for (unsigned int i = 0; i < count; ++i)
            {
                Register r;
                r.offset = offset;
                r.slot = (unsigned int)in.number(FVM_SWD_U8_BYTES);
                r.name = in.string();
                s.registers.push_back(r);
            }
        }
        else
        {
            throw FVM_UNSUPPORTED;
        }
    }
    if (!ended || !has_id || in.at != in.size)
    {
        throw FVM_INVALID_ARGUMENT;
    }
    if (s.lines.size())
    {
        std::qsort(s.lines.begin(), s.lines.size(), sizeof(Line), compare_lines);
    }
    for (size_t i = 0; i < s.lines.size(); ++i)
    {
        const Line &l = s.lines[i];
        const Module *m = module(s, l.module);
        if (!m || l.line > m->lines)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        if (i && l.offset == s.lines[i - 1].offset &&
            (l.module != s.lines[i - 1].module || l.line != s.lines[i - 1].line))
        {
            throw FVM_INVALID_ARGUMENT;
        }
    }
}


/* EN: Index last path components once for safe namespace-relative presentation.
 * RU: Единожды вычислить уникальность имён для показа в другом пространстве имён. */
void index_basenames(FVM_DebugSymbols &symbols)
{
    typedef fvm_detail::map<fvm_detail::string, size_t> Counts;
    Counts counts;
    for (size_t i = 0; i < symbols.modules.size(); ++i)
    {
        const char *name = symbols.modules[i].name.c_str();
        const char *base = name;
        for (const char *at = name; *at; ++at)
        {
            if (*at == '/' || *at == '\\')
            {
                base = at + 1;
            }
        }
        ++counts[fvm_detail::string(base)];
    }
    for (size_t i = 0; i < symbols.modules.size(); ++i)
    {
        Module &m = symbols.modules[i];
        size_t at = m.name.size();
        while (at && m.name[at - 1] != '/' && m.name[at - 1] != '\\')
        {
            --at;
        }
        m.basename_unique = counts.find(fvm_detail::string(m.name.c_str() + at))->second == 1;
    }
}
