/* Copyright (c) 2026 bhgv
 * EN: Private SWD records and bounds-checked byte reader.
 * RU: Закрытые записи SWD и чтение байтов с проверкой границ.
 */

namespace
{ /* Parsed source bytes are copied, never interpreted as paths or executed. */


struct Module
{
    unsigned long lines;           /* Number of source lines, validated once during import. */
    unsigned long id;              /* SWD module identity. */
    fvm_detail::string name, text; /* Owned author-supplied filename and source contents. */
    bool basename_unique;          /* The last path component names only this module. */


    Module() : lines(1), id(0), basename_unique(false)
    {
    } /* Initialize a module awaiting a script record. */
};


/* POD line records can be sorted without moving owned strings. */
struct Line
{
    unsigned long module, line, offset; /* Module ID, one-based line and absolute SWF offset. */
    bool breakpoint;                   /* Stop before this mapped action when enabled. */
    bool breakpoint_first;             /* First enabled record for this module and line. */
};


/* Track the originating line and live frame until the next stop or frame return. */
struct LineStep
{
    const FVM_CrashActivation *frame; /* Borrowed frame, cleared as it leaves the activation chain. */
    unsigned long module, line;      /* Source coordinates when the step was requested. */
    unsigned int depth;              /* Deepest script call considered for this step. */
    bool armed;                      /* Wait for a mapped action in the admitted frames. */

    LineStep() : frame(0), module(0), line(0), depth(0), armed(false)
    {
    }
};


/* A register declaration applies from its absolute code position. */
struct Register
{
    unsigned long offset;    /* Absolute uncompressed SWF offset. */
    unsigned int slot;       /* AVM1 register identity. */
    fvm_detail::string name; /* Owned source local name. */


    Register() : offset(0), slot(0)
    {
    } /* Initialize an unused register descriptor. */
};


/* Sticky bounds are represented by a caught status, never by reading beyond input. */
struct Reader
{
    const unsigned char *p; /* Borrowed symbol input. */
    size_t size, at;        /* Input size and next unread byte. */


    Reader(const void *data, size_t n) : p((const unsigned char *)data), size(n), at(0)
    {
    }


    /* Validate a span before consuming any byte. */
    void require(size_t n)
    {
        if (n > size - at)
        {
            throw FVM_INVALID_ARGUMENT;
        }
    }


    /* Read little-endian SWD integers without unaligned pointer dereferences. */
    unsigned long number(unsigned int n)
    {
        require(n);
        unsigned long v = 0;
        for (unsigned int i = 0; i < n; ++i)
        {
            v |= (unsigned long)p[at++] << (FVM_SWD_BYTE_BITS * i);
        }
        return v;
    }


    /* Read terminated author bytes with an input-bounded terminator search. */
    fvm_detail::string string()
    {
        require(1);
        const void *end = std::memchr(p + at, 0, size - at);
        if (!end)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        size_t n = (const unsigned char *)end - (p + at);


        fvm_detail::string v((const char *)p + at, n);
        at += n + 1;
        return v;
    }
};


/* Sort equal offsets deterministically; conflicting source records are rejected later. */
int compare_lines(const void *left, const void *right)
{
    const Line &a = *(const Line *)left, &b = *(const Line *)right;
    return a.offset < b.offset ? -1 : a.offset > b.offset ? 1 : 0;
}
} // namespace
