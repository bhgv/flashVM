/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish owned compiler output into rooted Dis result slots.
 * RU: Публикация собственных результатов компилятора в корни Dis.
 */

/* EN: Exact generated result tuple, copied for packed slots.
 * RU: Точный кортеж результата, копируемый для packed slots. */
typedef struct
{
    WORD stage;      /* Result stage from Fircompiler constants. */
    Array *artifact; /* [GC:] Caller-mapped fresh byte array. */
    Array *debug;    /* [GC:] Caller-mapped fresh debug byte array. */
    String *message; /* [GC:] Caller-mapped copied diagnostic. */
    WORD kind;       /* Source diagnostic enum, zero otherwise. */
    WORD line;       /* One-based source line, zero if absent. */
    WORD offset;     /* Zero-based byte offset, minus one if absent. */
    WORD length;     /* Exact diagnostic span bytes. */
    String *file;    /* [GC:] Copied diagnostic include path, or nil. */
    String *note;    /* [GC:] Copied text of the first located error, or nil. */
} CompilerResult;


/* [GC:] EN: Protected publisher borrows the rooted tuple and complete C output.
 * RU: Защищённая публикация заимствует rooted tuple и готовый результат C. */
typedef struct
{
    void *result;             /* Borrowed caller result, never retained after native return. */
    DvmCompileOutput *output; /* Borrowed C buffers; outer callback always disposes them. */
} CompilerBuild;


/* [GC:] EN: Clear all previous tuple roots before their destructors run. result is
 * borrowed, possibly packed caller storage. Reject malformed/multiply aliased
 * owners before mutation. No allocation or asynchronous work occurs.
 * RU: Обнулить корни result до деструкторов. Packed tuple заимствован;
 * неверные и кратные владельцы отвергаются до изменений, без аллокаций. */
static void clear_result(void *result)
{
    CompilerResult empty;
    void *owners[5];
    owners[0] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, artifact));
    owners[1] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, debug));
    owners[2] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, message));
    owners[3] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, file));
    owners[4] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, note));
    dvm_sys_owners(owners, sizeof(owners) / sizeof(owners[0]));
    memset(&empty, 0, sizeof(empty));
    empty.stage = DVM_COMPILE_RESOURCE;
    empty.offset = -1;
    empty.artifact = H;
    empty.debug = H;
    empty.message = H;
    empty.file = H;
    empty.note = H;
    memmove(result, &empty, sizeof(empty));
    destroy(owners[0]);
    destroy(owners[1]);
    destroy(owners[2]);
    destroy(owners[3]);
    destroy(owners[4]);
}


/* [GC:] EN: Copy native bytes into a new mapped VM array, rooting it before any
 * later allocation. slot is borrowed packed return storage; bytes/size are
 * bounded native input. Allocation exceptions are handled by the outer protect.
 * RU: Скопировать bytes/size в новый массив и укоренить его в slot.
 * Исключения аллокации обрабатывает внешний kprotect. */
static void publish_bytes(void *slot, const unsigned char *bytes, size_t size)
{
    Array *array;
    if (!size)
    {
        return;
    }
    array = H2D(Array *, heaparray(&Tbyte, size));
    memmove(slot, &array, sizeof(array));
    memmove(array->data, bytes, size);
}


/* [GC:] EN: Publish complete independently copied outputs under kprotect. argument
 * is a borrowed C builder. Return one after all allocations; success stage is
 * written last so partial construction can never advertise a successful build.
 * RU: Опубликовать собственные копии из argument под kprotect.
 * Вернуть один после аллокаций; стадия успеха записывается последней. */
static int publish_result(void *argument)
{
    CompilerBuild *build = argument;
    DvmCompileOutput *output = build->output;
    WORD value;
    publish_bytes((uchar *)build->result + offsetof(CompilerResult, artifact), output->artifact, output->artifact_size);
    publish_bytes((uchar *)build->result + offsetof(CompilerResult, debug), output->debug, output->debug_size);
    retstr(output->message, (uchar *)build->result + offsetof(CompilerResult, message));
    if (output->file[0])
    {
        retstr(output->file, (uchar *)build->result + offsetof(CompilerResult, file));
    }
    if (output->note[0])
    {
        retstr(output->note, (uchar *)build->result + offsetof(CompilerResult, note));
    }
    value = output->kind;
    memmove((uchar *)build->result + offsetof(CompilerResult, kind), &value, sizeof(value));
    value = output->line;
    memmove((uchar *)build->result + offsetof(CompilerResult, line), &value, sizeof(value));
    value = output->offset;
    memmove((uchar *)build->result + offsetof(CompilerResult, offset), &value, sizeof(value));
    value = output->length;
    memmove((uchar *)build->result + offsetof(CompilerResult, length), &value, sizeof(value));
    value = output->stage;
    memmove(build->result, &value, sizeof(value));
    return 1;
}
