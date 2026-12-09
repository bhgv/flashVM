/* Copyright (c) 2026 bhgv
 * EN: Write bounded native report text with signal-safe scalar formatting.
 * RU: Формировать ограниченный нативный отчёт без небезопасного форматирования.
 */

enum
{
    IDE_NATIVE_TEXT = 12288 /* Bound each native report and allow multiple reports in one viewer. */
};


/* EN: Caller-owned text buffer; all writes are bounded even in a handler.
 * RU: Буфер текста вызывающего. Запись ограничена и в обработчике сигнала. */
typedef struct
{
    char bytes[IDE_NATIVE_TEXT]; /* Visible report bytes, not necessarily NUL-terminated. */
    size_t size;                 /* Used bytes. */
} NativeText;


/* EN: Append a NUL-terminated text field to report up to its capacity.
 * RU: Добавить строку s в report в пределах ёмкости. */
static void append_text(NativeText *report, const char *s)
{
    while (*s && report->size < sizeof(report->bytes))
    {
        report->bytes[report->size++] = *s++;
    }
}


/* EN: Append an unsigned machine value in decimal or lowercase hex.
 * RU: Добавить беззнаковое машинное число в десятичном или шестнадцатеричном виде. */
static void append_number(NativeText *report, uintptr_t number, unsigned base)
{
    char digits[3 * sizeof(uintptr_t) + 1];
    size_t count = 0;
    digits[sizeof(digits) - 1] = 0;
    do
    {
        digits[sizeof(digits) - 2 - count++] = "0123456789abcdef"[number % base];
        number /= base;
    } while (number);
    append_text(report, digits + sizeof(digits) - 1 - count);
}


/* EN: Format sample's thread and up to limit addresses with ELF offsets.
 * RU: Записать поток sample и до limit адресов со смещениями ELF. */
static void append_sample(NativeText *report, const NativeSample *sample, unsigned limit)
{
    unsigned i;
    append_text(report, "Thread ");
    append_number(report, (uintptr_t)sample->tid, 10);
    append_text(report, "\n");
    for (i = 0; i < sample->count && i < limit; ++i)
    {
        const uintptr_t pc = sample->pc[i];
        const NativeModule *module = locate_module(pc);
        append_text(report, "  #");
        append_number(report, i, 10);
        append_text(report, " 0x");
        append_number(report, pc, 16);
        if (module && *module->path)
        {
            append_text(report, " ");
            append_text(report, module->path);
            append_text(report, "+0x");
            append_number(report, pc - module->bias, 16);
            if (module->identity)
            {
                append_text(report, " @");
                append_number(report, (uintptr_t)module->identity, 16);
            }
        }
        if (i >= sample->confirmed)
        {
            append_text(report, " [stack candidate]");
        }
        append_text(report, "\n");
    }
}
