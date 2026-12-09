/* Copyright (c) 2026 bhgv
 * EN: Identify and read an actually executed scalar return store.
 * RU: Найти и прочитать фактически исполненную скалярную запись результата.
 */


/* EN: Copy the preceding store only if the same activation really reached this return.
 * RU: Скопировать предыдущую запись, только если та же активация достигла этого возврата. */
static const Inst *previous_return_store(const DebugTarget *target, const REG *registers, const Inst *instruction,
                                         const DVM_DiagnosticLocation *location, Inst *copy)
{
    if (instruction->op == IRET && target->steps && !target->boundary &&
        target->registers.FP == registers->FP && target->registers.M == registers->M &&
        target->location.next_pc == location->next_pc - 1)
    {
        *copy = target->instruction;
        return copy;
    }
    return NULL;
}


/* EN: A return comparison is attached to the authored return line and function.
 * RU: Сравнение результата относится к авторской строке и функции возврата. */
static int return_line(const REG *registers, int point, int pc)
{
    const SblMap *map = dvm_debug_module_symbols(registers->M->m);
    SblEntry mark, site;
    const char *function = sblmap_function(map, point);
    const char *actual = sblmap_function(map, pc);
    return function && actual && !strcmp(function, actual) &&
        sblmap_entry(map, point, &mark) == SBL_OK && sblmap_entry(map, pc, &site) == SBL_OK &&
        mark.start_file == site.start_file && mark.start_line && mark.start_line == site.start_line;
}


/* [GC:] EN: Read the typed result in the validated caller slot after a direct store.
 * RU: Прочитать типизированный результат в проверенной ячейке вызывающего кадра. */
static DebugReturnValue read_return_value(const REG *registers, const Inst *store)
{
    DebugReturnValue result = {0};
    if (!store || UDST(store->add) != (AFP | AIND) || store->d.i.f != REGRET * IBY2WD || store->d.i.s)
    {
        return result;
    }
    size_t width;
    int kind;
    switch (store->op)
    {
        case IMOVB: case IADDB: case ISUBB: case IMULB: case IDIVB: case IMODB:
        case IANDB: case IORB: case IXORB: case ISHLB: case ISHRB: case ICVTWB:
            width = sizeof(uchar);
            kind = 'b';
            break;
        case IMOVW: case IADDW: case ISUBW: case IMULW: case IDIVW: case IMODW:
        case IANDW: case IORW: case IXORW: case ISHLW: case ISHRW: case ILSRW:
        case ICVTBW: case ICVTLW: case ICVTFW: case ICVTSW:
            width = sizeof(WORD);
            kind = 'i';
            break;
        case IMOVL: case IADDL: case ISUBL: case IMULL: case IDIVL: case IMODL:
        case IANDL: case IORL: case IXORL: case ISHLL: case ISHRL: case ILSRL: case ICVTWL: case ICVTFL:
            width = sizeof(LONG);
            kind = 'B';
            break;
        case IMOVF: case IADDF: case ISUBF: case IMULF: case IDIVF: case INEGF: case ICVTWF: case ICVTLF:
            width = sizeof(double);
            kind = 'f';
            break;
        default: return result;
    }
    Frame *frame = (Frame *)registers->FP;
    Type *caller = frame->fp ? dvm_debug_frame_type(frame->fp) : NULL;
    Type *callee = dvm_debug_frame_type(frame);
    size_t slot = REGRET * IBY2WD;
    if (!caller || !callee || (size_t)callee->size < slot + sizeof(void *))
    {
        return result;
    }
    DVM_RangeAccess access = {0};
    if (dvm_managed_ranges_begin(registers->FP + slot, sizeof(void *), NULL, 0, &access) != DVM_CELL_ACQUIRED)
    {
        return result;
    }
    void *value;
    memcpy(&value, registers->FP + slot, sizeof(value));
    uintptr_t begin = (uintptr_t)frame->fp;
    uintptr_t address = (uintptr_t)value;
    size_t offset = address >= begin ? address - begin : 0;
    size_t mapped = offset / sizeof(void *);
    if (offset >= NREG * IBY2WD && offset % width == 0 && offset <= (size_t)caller->size &&
        width <= (size_t)caller->size - offset &&
        (mapped / 8 >= (size_t)caller->np || !(caller->map[mapped / 8] & (0x80U >> (mapped % 8)))) &&
        dvm_range_access_extend(&access, value, width) == DVM_CELL_ACQUIRED)
    {
        result.kind = kind;
        if (kind == 'f')
        {
            memcpy(&result.real, value, width);
        }
        else if (kind == 'b')
        {
            result.number = *(const uchar *)value;
        }
        else if (kind == 'i')
        {
            WORD word;
            memcpy(&word, value, width);
            result.number = word;
        }
        else
        {
            LONG word;
            memcpy(&word, value, width);
            result.number = word;
        }
    }
    if (!dvm_range_access_end(&access))
    {
        abort();
    }
    return result;
}
