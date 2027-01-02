/* Copyright (c) 2027 bhgv
 * EN: Compile patterns with Coco/R and run Thompson code on Unicode scalars.
 * RU: Компиляция шаблонов через Coco/R и исполнение кода Томпсона на Unicode.
 */
#include "pattern.h"
#include <pthread.h>
#include <string.h>

/* EN: Consuming instructions precede the epsilon and terminal instructions.
 * RU: Команды чтения идут перед пустыми переходами и концом. */
enum PatternOp
{
    OP_LITERAL,   /* Consume an exact folded scalar. */
    OP_ANY,       /* Consume any scalar. */
    OP_CLASS,     /* Consume a scalar in a range. */
    OP_NOT_CLASS, /* Consume a scalar outside all ranges. */
    OP_JUMP,      /* Advance without consuming input. */
    OP_SPLIT,     /* Schedule both successors without consuming input. */
    OP_START,     /* Continue at the beginning of the name. */
    OP_END,       /* Continue at the end of the name. */
    OP_ACCEPT     /* Successful match at the end of the name. */
};

/* EN: A fragment exposes one unpatched exit; choices preserve glob limits.
 * RU: У фрагмента один ещё не связанный выход. choices сохраняет границу glob. */
typedef struct Fragment
{
    uint16_t start; /* Entry. */
    uint16_t end; /* Unpatched exit. */
    unsigned choices; /* Equivalent expansion count for glob groups. */
} Fragment;

/* EN: Lexer and compiler state, borrowed only during a serialized parse.
 * RU: Состояние лексера и компилятора на время защищённого разбора. */
typedef struct PatternBuild
{
    DvmPattern *pattern; /* Destination supplied by the request. */
    unsigned char tokens[DVM_PATTERN_LIMIT + 1]; /* Mode byte then one byte per token. */
    uint8_t op[DVM_PATTERN_LIMIT + 1]; /* Operand token opcode. */
    uint16_t argument[DVM_PATTERN_LIMIT + 1]; /* Operand token payload. */
    int count; /* Used normalized tokens. */
    int glob; /* Apply the existing expansion limit to glob grammar. */
    int error; /* Reject syntax or instruction overflow. */
} PatternBuild;

static pthread_mutex_t parser_lock = PTHREAD_MUTEX_INITIALIZER; /* Generated scanner and parser share globals. */
static PatternBuild *active; /* Borrowed only inside parser_lock. */

int dvm_pattern_scalar(const unsigned char *src, int count, int *cursor)
{
    int i = *cursor;
    uint32_t c = src[i++];
    uint32_t minimum = 0;
    int tail = 0;
    if (c >= 0xc2 && c <= 0xdf)
    {
        c &= 31;
        minimum = 0x80;
        tail = 1;
    }
    else if (c >= 0xe0 && c <= 0xef)
    {
        c &= 15;
        minimum = 0x800;
        tail = 2;
    }
    else if (c >= 0xf0 && c <= 0xf4)
    {
        c &= 7;
        minimum = 0x10000;
        tail = 3;
    }
    else if (c >= 0x80)
    {
        return -1;
    }
    if (count - i < tail)
    {
        return -1;
    }
    for (int j = 0; j < tail; ++j)
    {
        uint32_t next = src[i++];
        if ((next & 0xc0) != 0x80)
        {
            return -1;
        }
        c = (c << 6) | (next & 63);
    }
    if (c < minimum || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
    {
        return -1;
    }
    *cursor = i;
    return (int)c;
}

uint32_t dvm_pattern_fold(uint32_t c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0x410 && c <= 0x42f))
    {
        return c + 32;
    }
    return c == 0x401 ? 0x451 : c;
}

/* EN: Append one consuming operand or epsilon instruction. Slot zero is invalid.
 * RU: Добавить читающую команду или пустой переход. Нулевая позиция недопустима. */
static uint16_t emit(int op, uint16_t next, uint16_t other)
{
    DvmPattern *pattern = active->pattern;
    if (pattern->count == DVM_PATTERN_CODE)
    {
        active->error = 1;
        return 0;
    }
    uint16_t index = pattern->count++;
    pattern->code[index] = (DvmPatternInstruction){next, other, op};
    return index;
}

/* EN: Empty sequence with a patchable exit.
 * RU: Пустая последовательность со связываемым выходом. */
static Fragment empty(void)
{
    uint16_t index = emit(OP_JUMP, 0, 0);
    return (Fragment){index, index, 1};
}

/* EN: One operation followed by a patchable exit.
 * RU: Одна операция со связываемым выходом. */
static Fragment atom(int op, uint16_t argument)
{
    uint16_t end = emit(OP_JUMP, 0, 0);
    return (Fragment){emit(op, end, argument), end, 1};
}

/* EN: Retrieve the Unicode operand produced by the lexer at token position.
 * RU: Получить Unicode-операнд лексера по позиции токена. */
static Fragment operand(long position)
{
    if (position < 1 || position >= active->count)
    {
        active->error = 1;
        return empty();
    }
    return atom(active->op[position], active->argument[position]);
}

/* EN: Connect two fragments without copying any instructions.
 * RU: Связать фрагменты без копирования инструкций. */
static Fragment join(Fragment left, Fragment right)
{
    active->pattern->code[left.end].next = right.start;
    unsigned choices = left.choices * right.choices;
    if (active->glob && choices > 32)
    {
        active->error = 1;
        choices = 1;
    }
    return (Fragment){left.start, right.end, choices};
}

/* EN: Branch to both alternatives and merge their exits.
 * RU: Создать развилку и связать выходы обеих ветвей. */
static Fragment alternate(Fragment left, Fragment right)
{
    uint16_t end = emit(OP_JUMP, 0, 0);
    active->pattern->code[left.end].next = end;
    active->pattern->code[right.end].next = end;
    return (Fragment){emit(OP_SPLIT, left.start, right.start), end, left.choices + right.choices};
}

/* EN: Produce optional or repeating control flow; closure deduplicates loops.
 * RU: Создать необязательный переход или цикл. Замыкание исключает повторы. */
static Fragment repeat(Fragment child, int quantifier)
{
    uint16_t end = emit(OP_JUMP, 0, 0);
    uint16_t branch = emit(OP_SPLIT, child.start, end);
    active->pattern->code[child.end].next = quantifier == '?' ? end : branch;
    return (Fragment){quantifier == '+' ? child.start : branch, end, child.choices};
}

/* EN: Append the accept instruction and publish the start index after parsing.
 * RU: Добавить команду приёма и сохранить начальную позицию после разбора. */
static void finish(Fragment result)
{
    if (active->glob && result.choices > 32)
    {
        active->error = 1;
    }
    active->pattern->code[result.end].next = emit(OP_ACCEPT, 0, 0);
    active->pattern->start = result.start;
}

#define Custom_Error dirpattern_Custom_Error
#include "dirpatp.c"

/* EN: Decode the normalized token operand table. A class owns a consecutive
 * range of operand slots; both byte counts fit in the instruction argument.
 * RU: Наполнить таблицу операндов. Класс занимает последовательные позиции;
 * индекс и число диапазонов умещаются в аргумент команды. */
static int lex(PatternBuild *build, const unsigned char *text, int length)
{
    uint32_t runes[DVM_PATTERN_LIMIT];
    DvmPattern *pattern = build->pattern;
    int n = 0;
    for (int i = 0; i < length;)
    {
        int c = dvm_pattern_scalar(text, length, &i);
        if (c < ' ' || c == '/' || n == DVM_PATTERN_LIMIT)
        {
            return 0;
        }
        runes[n++] = dvm_pattern_fold((uint32_t)c);
    }
    int regex = length >= 3 && memcmp(text, "re:", 3) == 0;
    int literal = length >= 5 && memcmp(text, "text:", 5) == 0;
    build->glob = !regex;
    build->tokens[0] = regex ? 'r' : 'g';
    build->count = 1;
    pattern->all = !literal && !regex && (n == 0 || (n == 1 && runes[0] == '*'));
    int brace = 0;
    for (int i = regex * 3 + literal * 5; i < n; ++i)
    {
        uint32_t c = runes[i];
        int t = build->count++;
        build->tokens[t] = 'l';
        build->op[t] = OP_LITERAL;
        if (literal)
        {
            /* The remaining characters have no syntax. */
        }
        else if (regex && c == '\\')
        {
            if (++i == n)
            {
                return 0;
            }
            c = runes[i];
        }
        else if (c == '[')
        {
            int end = i + 1;
            while (end < n && runes[end] != ']')
            {
                ++end;
            }
            if (end < n)
            {
                int first = i + 1;
                int negative = first < end &&
                    (runes[first] == '^' || (!regex && runes[first] == '!'));
                uint16_t start = pattern->atoms;
                for (int j = first + negative; j < end;)
                {
                    uint32_t low = runes[j++];
                    uint32_t high = low;
                    if (j + 1 < end && runes[j] == '-')
                    {
                        high = runes[j + 1];
                        j += 2;
                    }
                    pattern->low[pattern->atoms] = low;
                    pattern->high[pattern->atoms++] = high;
                }
                build->op[t] = negative ? OP_NOT_CLASS : OP_CLASS;
                build->argument[t] = (uint16_t)((start << 8) | (pattern->atoms - start));
                i = end;
                continue;
            }
            if (regex)
            {
                return 0;
            }
        }
        else if (regex)
        {
            if (c < 128 && strchr(".*+?()|^$", (int)c))
            {
                build->tokens[t] = (unsigned char)c;
                continue;
            }
            if (c == '{' || c == '}')
            {
                return 0;
            }
        }
        else if (c == '?' || c == '*' || c == '{' || c == '}' || (c == ',' && brace))
        {
            if (c == '{' || c == '}')
            {
                brace = c == '{';
            }
            build->tokens[t] = c == '?' ? '.' : (unsigned char)c;
            continue;
        }
        build->argument[t] = pattern->atoms;
        pattern->low[pattern->atoms++] = c;
    }
    return 1;
}

int dvm_pattern_compile(DvmPattern *pattern, const unsigned char *text, int length)
{
    PatternBuild build = {0};
    *pattern = (DvmPattern){0};
    build.pattern = pattern;
    pattern->count = 1;
    if (!lex(&build, text, length))
    {
        return 0;
    }
    if (pattern->all)
    {
        return 1;
    }
    pthread_mutex_lock(&parser_lock);
    active = &build;
    errors = 0;
    ErrDist = MinErrDist;
    Parse(build.tokens, build.count);
    int ok = !build.error && Successful() && Sym == EOF_Sym;
    active = NULL;
    pthread_mutex_unlock(&parser_lock);
    return ok;
}

/* EN: One independent closure frontier; a generation mark admits a PC only once.
 * RU: Один фронт замыкания. Метка поколения добавляет инструкцию один раз. */
typedef struct States
{
    uint16_t queue[DVM_PATTERN_CODE]; /* Epsilon and consuming states. */
    unsigned int seen[DVM_PATTERN_CODE]; /* Last generation that reached each PC. */
    unsigned int generation; /* Current input position for this frontier. */
    uint16_t count; /* Count of queued instructions. */
} States;

/* EN: Schedule an instruction at most once in the current frontier.
 * RU: Поставить инструкцию в очередь текущего фронта не более одного раза. */
static void push(States *states, uint16_t index)
{
    if (states->seen[index] != states->generation)
    {
        states->seen[index] = states->generation;
        states->queue[states->count++] = index;
    }
}

/* EN: Check a predecoded literal or class without parsing any pattern text.
 * RU: Проверить готовый литерал или класс без чтения текста шаблона. */
static int consumes(const DvmPattern *pattern, DvmPatternInstruction ins, uint32_t c)
{
    if (ins.op == OP_ANY)
    {
        return 1;
    }
    if (ins.op == OP_LITERAL)
    {
        return c == pattern->low[ins.other];
    }
    int first = ins.other >> 8;
    int end = first + (ins.other & 255);
    for (int i = first; i < end; ++i)
    {
        if (pattern->low[i] <= c && c <= pattern->high[i])
        {
            return ins.op == OP_CLASS;
        }
    }
    return ins.op == OP_NOT_CLASS;
}

int dvm_pattern_match(const DvmPattern *pattern, const uint32_t *name, int size)
{
    if (pattern->all)
    {
        return 1;
    }
    States current = {0};
    current.generation = 1;
    push(&current, pattern->start);
    for (int i = 0; current.count; ++i)
    {
        uint16_t successors[DVM_PATTERN_CODE];
        uint16_t count = 0;
        uint32_t c = i < size ? dvm_pattern_fold(name[i]) : 0;
        for (int j = 0; j < current.count; ++j)
        {
            DvmPatternInstruction ins = pattern->code[current.queue[j]];
            if (ins.op == OP_ACCEPT)
            {
                if (i == size)
                {
                    return 1;
                }
            }
            else if (ins.op == OP_SPLIT)
            {
                push(&current, ins.next);
                push(&current, ins.other);
            }
            else if (ins.op == OP_JUMP || (ins.op == OP_START && i == 0) ||
                     (ins.op == OP_END && i == size))
            {
                push(&current, ins.next);
            }
            else if (i < size && ins.op <= OP_NOT_CLASS && consumes(pattern, ins, c))
            {
                successors[count++] = ins.next;
            }
        }
        current.count = 0;
        ++current.generation;
        for (int j = 0; j < count; ++j)
        {
            push(&current, successors[j]);
        }
    }
    return 0;
}
