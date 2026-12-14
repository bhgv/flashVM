/* Copyright (c) 2026 bhgv
 * EN: Connect the shared E4X lexical goal to native Coco/R expressions and lowering.
 * RU: Связать общий режим E4X с выражениями Coco/R и нативным понижением.
 */

static int Sym; /* Lookahead owned by the generated parser. */
static void Get(void);
static void AbcArgument(int *result, int callback);
void source_seek_markup(long position);


/* EN: Stage the current literal while nested expressions use the same scanner.
 * RU: Собрать текущий литерал, пока вложенные выражения используют тот же сканер. */
typedef struct NativeXmlLiteral
{
    long cursor;     /* Beginning of the next raw markup slice. */
    int constructor; /* Built-in XML or XMLList captured before interpolation. */
    int text;        /* SSA value of preceding markup, or -1 before the first slice. */
} NativeXmlLiteral;

static NativeXmlLiteral *xml_current; /* Borrows the active parser stack frame. */


/* EN: Reserve one level in the same recursion budget as native expressions.
 * RU: Зарезервировать уровень в общем пределе вложенности выражений. */
static int NativeXmlEnter(void)
{
    if (depth >= 64)
    {
        return 0;
    }
    ++depth;
    return 1;
}

static long NativeXmlInterpolate(long position, int part);

#define E4X_BYTE S_CurrentCh
#define E4X_EXPRESSION NativeXmlInterpolate
#define E4X_ENTER NativeXmlEnter
#define E4X_LEAVE() (--depth)
#include "e4x_markup.inc"
#undef E4X_BYTE
#undef E4X_EXPRESSION
#undef E4X_ENTER
#undef E4X_LEAVE


/* EN: Append raw source up to end using complete UTF-8 characters in each FIR token.
 * RU: Добавить байты до end, сохранив целые символы UTF-8 в каждой лексеме FIR. */
static void NativeXmlSlice(NativeXmlLiteral *literal, long end)
{
    while (literal->cursor < end)
    {
        char bytes[97];
        long next = end;
        if (next - literal->cursor > (long)sizeof(bytes) - 1)
        {
            next = literal->cursor + sizeof(bytes) - 1;
            while ((S_CurrentCh(next) & 0xc0) == 0x80)
            {
                --next;
            }
        }
        const int size = (int)(next - literal->cursor);
        S_GetString(literal->cursor, size, bytes, size);
        literal->text = source_abc_xml_join(literal->text, source_abc_xml_text(bytes, (size_t)size));
        literal->cursor = next;
    }
}


/* EN: Lower one braced interpolation with the escaping required by its XML position.
 * RU: Понизить подстановку в фигурных скобках с экранированием для её позиции XML. */
static long NativeXmlInterpolate(long position, int part)
{
    if (part == E4X_NAME)
    {
        source_error(FIR_DIAG_SEMANTIC, 0, position, 1, "computed XML tag and attribute names are not supported");
        return -1;
    }
    NativeXmlLiteral *literal = xml_current;
    NativeXmlSlice(literal, position);
    source_seek_markup(position + 1);
    Get();
    int value = 0;
    AbcArgument(&value, 0);
    if (Sym != RbraceSym)
    {
        return -1;
    }
    const int attribute = part == E4X_ATTRIBUTE;
    if (attribute)
    {
        literal->text = source_abc_xml_join(literal->text, source_abc_xml_text("\"", 1));
    }
    literal->text = source_abc_xml_join(literal->text, source_abc_xml_escape(literal->constructor, value, attribute));
    if (attribute)
    {
        literal->text = source_abc_xml_join(literal->text, source_abc_xml_text("\"", 1));
    }
    literal->cursor = S_NextPos + S_NextLen;
    return literal->cursor;
}


/* EN: Finish a literal and restore ordinary lookahead after its full byte span.
 * RU: Завершить литерал и вернуть обычный предпросмотр после всех его байтов. */
static int NativeXml(long start)
{
    const int line = S_Line;
    const int column = S_Col;
    source_token("", line, start, 1, 0);
    const SourceMark mark = source_mark();
    const int list = S_CurrentCh(start + 1) == '>';
    NativeXmlLiteral literal = {start + (list ? 2 : 0), source_abc_constructor(list ? "XMLList" : "XML"), -1};
    NativeXmlLiteral *previous = xml_current;
    xml_current = &literal;
    long end = XmlElement(start);
    xml_current = previous;
    int value = 0;
    if (end < 0)
    {
        source_error(FIR_DIAG_SYNTAX, 0, start, 1, "invalid E4X literal in native AS3 source");
        end = start;
        while (S_CurrentCh(end))
        {
            ++end;
        }
    }
    else
    {
        source_restore(mark);
        NativeXmlSlice(&literal, end - (list ? 3 : 0));
        const int text = literal.text < 0 ? source_abc_xml_text("", 0) : literal.text;
        value = source_abc_construct(literal.constructor, &text, 1);
    }
    source_seek_markup(end);
    S_NextPos = start;
    S_NextLen = (int)(end - start);
    S_NextLine = line;
    S_NextCol = column;
    Get();
    return value;
}
