/* Copyright (c) 2026 bhgv
 * EN: Capture complete module blocks and direct declarations using lexer boundaries.
 * RU: Сбор полных блоков module и их деклараций по границам токенов.
 */
#define _POSIX_C_SOURCE 200809L
#include "limbo.h"
#include "y.tab.h"
#include "interface_source.h"
#include <unistd.h>


typedef struct Capture
{
    Biobuf *input; /* Current compiler input frame. */
    unsigned depth; /* Brace depth within the declaration or body. */
    vlong first; /* Physical offset of the current top-level statement. */
    Src span; /* Lexical start and end of the active module block. */
    int module; /* The lexer recognized the module keyword at depth zero. */
    vlong member; /* Offset of the first token of the current direct member. */
    unsigned count; /* Number of staged direct member ranges. */
    LimboSourceMember members[STYXRPC_DIS_SYMBOL_LIMIT]; /* Transient source ranges. */
} Capture;

static Capture capture; /* One translation runs on this compiler's thread. */
static LimboInterfaceSource *sources; /* Owned module excerpts, reset between inputs. */


/* EN/RU: See interface_source.h. / См. interface_source.h. */
void limbo_interface_reset(void)
{
    while (sources)
    {
        LimboInterfaceSource *next = sources->next;
        free((void *)sources->source.data);
        free(sources);
        sources = next;
    }
    capture = (Capture){.first = -1, .member = -1};
}


/* EN: Compare lexer coordinates, preserving order within the same line.
 * RU: Сравнить позиции лексера, сохранив порядок внутри строки. */
static int before(Line a, Line b)
{
    return a.line < b.line || (a.line == b.line && a.pos < b.pos);
}


/* EN: Preserve the accepted declaration using the same open input descriptor.
 * RU: Сохранить разобранную декларацию через тот же открытый вход. */
static void save(vlong end, Line stop)
{
    if (capture.first < 0 || end <= capture.first || (uvlong)(end - capture.first) >= STYXRPC_DIS_INFO_LIMIT - 2)
    {
        return;
    }
    size_t size = (size_t)(end - capture.first);
    LimboInterfaceSource *block = malloc(sizeof(*block) + capture.count * sizeof(*block->members));
    unsigned char *source = malloc(size + 2);
    if (!block || !source)
    {
        fatal("out of memory while retaining Limbo interface");
    }
    if (pread(Bfildes(capture.input), source, size, (off_t)capture.first) != (ssize_t)size)
    {
        free(source);
        free(block);
        fatal("cannot retain parsed Limbo interface");
    }
    source[size++] = ';';
    source[size++] = '\n';
    capture.span.stop = stop;
    block->span = capture.span;
    block->source = (StyxRpcDisBytes){source, size};
    block->count = capture.count;
    memcpy(block->members, capture.members, capture.count * sizeof(*block->members));
    block->next = sources;
    sources = block;
}


/* EN: Record the current direct member through a semicolon at module depth.
 * RU: Записать непосредственный член до точки с запятой на глубине module. */
static void member(vlong end)
{
    if (capture.member >= 0 && capture.count < STYXRPC_DIS_SYMBOL_LIMIT)
    {
        capture.members[capture.count++] = (LimboSourceMember){
            (size_t)(capture.member - capture.first), (size_t)(end - capture.member)};
    }
    capture.member = -1;
}


/* EN/RU: See interface_source.h. / См. interface_source.h. */
void limbo_interface_token(Biobuf *input, int token, vlong begin, vlong end, const Src *span)
{
    if (IBY2WD != 8 || debug['L'] || token < 0 || begin < 0 || end < begin)
    {
        return;
    }
    if (input != capture.input)
    {
        capture.input = input;
        capture.first = -1;
        capture.depth = 0;
        capture.module = 0;
    }
    if (!capture.depth)
    {
        if (token == ';')
        {
            capture.first = -1;
            return;
        }
        if (capture.first < 0)
        {
            capture.first = begin;
            capture.span.start = span->start;
        }
        if (token == Lmodule)
        {
            capture.module = 1;
            capture.count = 0;
            capture.member = -1;
        }
    }
    else if (capture.module && capture.depth == 1)
    {
        if (token == ';')
        {
            member(end);
        }
        else if (token != '}' && capture.member < 0)
        {
            capture.member = begin;
        }
    }
    if (token == '{')
    {
        ++capture.depth;
    }
    if (token == '}' && capture.depth && !--capture.depth)
    {
        if (capture.module)
        {
            save(end, span->stop);
        }
        capture.module = 0;
        capture.first = -1;
    }
}


/* EN/RU: See interface_source.h. / См. interface_source.h. */
const LimboInterfaceSource *limbo_interface_source(const Decl *module)
{
    for (const LimboInterfaceSource *block = sources; block; block = block->next)
    {
        if (!before(module->src.start, block->span.start) &&
            before(module->src.start, block->span.stop) &&
            module->src.stop.line == block->span.stop.line)
        {
            return block;
        }
    }
    return NULL;
}
