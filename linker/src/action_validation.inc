/* Copyright (c) 2026 bhgv
 * EN: Validate action payloads and local branches inside a SWO action block.
 * RU: Проверить команды и локальные переходы внутри блока SWO.
 */

#define SWL_AVM1_DEFINE_FUNCTION 0x9bU  /* Legacy named-local function. */
#define SWL_AVM1_DEFINE_FUNCTION2 0x8eU /* Function with private registers. */
#define SWL_AVM1_STORE_REGISTER 0x87U  /* Copy stack top into a private register. */
#define SWL_AVM1_PUSH_REGISTER 4U      /* Push argument type for a register read. */


/* EN: Check n Push payload bytes at p against this function's register count.
 * RU: Проверить n байт аргументов Push в p с учётом банка регистров функции. */
static int push(const unsigned char *p, size_t n, unsigned registers)
{
    size_t i = 0, width;
    while (i < n)
    {
        unsigned type = p[i++];
        if (type == 0)
        {
            while (i < n && p[i])
            {
                ++i;
            }
            if (i == n)
            {
                return 0;
            }
            ++i;
        }
        else if (type == SWL_AVM1_PUSH_REGISTER)
        {
            if (i == n || p[i] == 0 || p[i] >= registers)
            {
                return 0;
            }
            ++i;
        }
        else
        {
            width = type == 5 ? 1 : type == 6 ? 8 : type == 7 ? 4 : 0;
            if (!width || width > n - i)
            {
                return 0;
            }
            i += width;
        }
    }
    return 1;
}


/* EN: Validate length bytes of an anonymous function at p. For Function2,
 * admit named parameters and a private bank with no implicit register loads.
 * Return the body offset and set registers, or return zero on invalid input.
 * RU: Проверить length байт анонимной функции p. Для Function2 допустить
 * именованные параметры и банк без неявной загрузки регистров. Вернуть
 * смещение тела и размер банка в registers или ноль при ошибке. */
static size_t function_body(const unsigned char *p, size_t length, int function2, unsigned *registers)
{
    if (length < 6 || p[0])
    {
        return 0;
    }
    size_t count = (size_t)p[1] | (size_t)p[2] << 8;
    if (count > SWL_AVM1_PARAMETERS)
    {
        return 0;
    }
    const unsigned char *names[SWL_AVM1_PARAMETERS];
    size_t at = 3;
    *registers = 0;
    if (function2)
    {
        if (length - at < 3 || p[at] < 2 || p[at + 1] || p[at + 2])
        {
            return 0;
        }
        *registers = p[at];
        at += 3;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (function2 && (at == length || p[at++] != 0))
        {
            return 0;
        }
        size_t start = at;
        while (at < length && p[at])
        {
            unsigned c = p[at];
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
                (at > start && c >= '0' && c <= '9')))
            {
                return 0;
            }
            ++at;
        }
        if (at == start || at == length || at - start > SWL_AVM1_PARAMETER_LENGTH)
        {
            return 0;
        }
        names[i] = p + start;
        for (size_t j = 0; j < i; ++j)
        {
            if (!strcmp((const char *)names[i], (const char *)names[j]))
            {
                return 0;
            }
        }
        ++at;
    }
    if (length - at < 3)
    {
        return 0;
    }
    size_t size = (size_t)p[at] | (size_t)p[at + 1] << 8;
    return size == length - at - 2 ? at + 2 : 0;
}


/* EN: Check the n-byte block at p at function_depth against its register count.
 * Validate branches within this block and descend with each child's own bank.
 * RU: Проверить n байт блока p на глубине function_depth с его регистровым
 * банком. Проверить локальные переходы и учесть банк каждой вложенной функции. */
static int actions(const unsigned char *p, size_t n, unsigned function_depth, unsigned registers)
{
    unsigned char *starts;
    size_t i = 0, length, end;
    int ok = 0, ended = 0;
    if (!n || n > 2u * 1024u * 1024u || p[n - 1])
    {
        return 0;
    }
    starts = (unsigned char *)calloc(n, 1);
    if (!starts)
    {
        return 0;
    }
    while (i < n)
    {
        unsigned op = p[i];
        starts[i++] = 1;
        if (!op)
        {
            if (i != n)
            {
                goto done;
            }
            ended = 1;
            break;
        }
        if (op >= 128)
        {
            if (n - i < 2)
            {
                goto done;
            }
            length = (size_t)p[i] | (size_t)p[i + 1] << 8;
            i += 2;
            if (length > n - i)
            {
                goto done;
            }
            if (op == 0x96)
            {
                if (!push(p + i, length, registers))
                {
                    goto done;
                }
            }
            else if (op == SWL_AVM1_DEFINE_FUNCTION || op == SWL_AVM1_DEFINE_FUNCTION2)
            {
                unsigned child_registers = 0;
                size_t body = 0;
                if (function_depth < SWL_AVM1_FUNCTION_DEPTH)
                {
                    body = function_body(p + i, length, op == SWL_AVM1_DEFINE_FUNCTION2, &child_registers);
                }
                if (!body || !actions(p + i + body, length - body, function_depth + 1, child_registers))
                {
                    goto done;
                }
            }
            else if (op == SWL_AVM1_STORE_REGISTER)
            {
                if (length != 1 || p[i] == 0 || p[i] >= registers)
                {
                    goto done;
                }
            }
            else if ((op != 0x99 && op != 0x9d) || length != 2)
            {
                goto done;
            }
            i += length;
        }
        else
        {
            switch (op)
            {
            case SWL_AVM1_RETURN:
                if (!function_depth)
                {
                    goto done;
                }
                break;
            case 0x10: /* Boolean And combines ordered binary64 equality predicates. */
            case 0x12: /* Not emitted by verified normalized bool inversion. */
            case 0x1c:
            case 0x1d:
            case 0x3c: /* DefineLocal for callback-local FIR values. */
            case SWL_AVM1_GET_MEMBER:
            case SWL_AVM1_SET_MEMBER:
            case 0x0c:
            case 0x0d:
            case 0x3f: /* Standard Modulo emitted by proven FIR int32 remainders. */
            case 0x60:
            case 0x64:
            case 0x65: /* BitURShift preserves the full unsigned ActionScript result. */
            case 0x0a:
            case 0x63:
            case 0x61:
            case 0x62: /* BitXor emitted by verified signed32 FIR operations. */
            case 0x0b:
            case 0x48:
            case 0x49:
            case 0x66: /* StrictEquals compares values without coercion. */
            case 0x67: /* Greater preserves AVM1 primitive conversion order. */
            case 0x47:
            case 0x4a:
            case 0x4c: /* PushDuplicate preserves a defined function while attaching capture metadata. */
            case 0x52:
            case 0x53: /* NewMethod emitted by FIR constructor lowering. */
            case 0x17:
            case 0x26:
                break;
            default:
                goto done;
            }
        }
    }
    if (!ended)
    {
        goto done;
    }
    i = 0;
    while (i < n)
    {
        unsigned op = p[i++];
        if (op >= 128)
        {
            int32_t offset;
            int64_t target;
            length = (size_t)p[i] | (size_t)p[i + 1] << 8;
            i += 2;
            end = i + length;
            if (op == 0x99 || op == 0x9d)
            {
                offset = (int32_t)p[i] | (int32_t)p[i + 1] << 8;
                if (offset >= 32768)
                {
                    offset -= 65536;
                }
                target = (int64_t)end + offset;
                if (target < 0 || (uint64_t)target >= n || !starts[(size_t)target])
                {
                    goto done;
                }
            }
            i = end;
        }
    }
    ok = 1;
done:
    free(starts);
    return ok;
}
