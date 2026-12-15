/* Copyright (c) 2026 bhgv
 * EN: Check scalar, table and reference instruction types.
 * RU: Проверять типы скалярных операций, таблиц и ссылок.
 */

        case O_I64:
            expected = T_I64;
            break;
        case O_TABLE_NEW:
            expected = T_TABLE_BIG;
            break;
        case O_TABLE_INDEX:
            if (a != T_TABLE_BIG || (c != T_I64 && c != T_STRING && c != T_TABLE_KEY))
            {
                goto bad_type;
            }
            expected = T_TABLE_SLOT;
            break;
        case O_TO_INT:
            if (a != T_I64 && a != T_I32 && a != T_BOOL)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_BIG_SHL:
        case O_BIG_SHR:
            if (a != T_I64 || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_BIG_LT:
        case O_BIG_EQ:
            if (a != T_I64 || c != T_I64)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_BIG_ADD:
        case O_BIG_SUB:
        case O_BIG_MUL:
        case O_BIG_NEG:
        case O_BIG_DIV:
        case O_BIG_MOD:
        case O_BIG_AND:
        case O_BIG_OR:
        case O_BIG_XOR:
        case O_BIG_NOT:
            if (a != T_I64 || (in->op != O_BIG_NEG && in->op != O_BIG_NOT && c != T_I64))
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_TO_BIG:
        case O_TO_TEXT:
            if (a != T_BOOL && a != T_I32 && a != T_I64 && a != T_STRING && a != T_TABLE_KEY)
            {
                goto bad_type;
            }
            expected = in->op == O_TO_BIG ? T_I64 : T_STRING;
            break;
        case O_VALUE_TYPE:
            if (abc ? !fir_abc_accepts(0, 0, a) :
                a != T_BOOL && a != T_I32 && a != T_I64 && a != T_STRING && a != T_TABLE_BIG &&
                    a != T_KEYS && a != T_TABLE_KEY)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_KEYS_AT:
            if (a != T_KEYS || c != T_I64)
            {
                goto bad_type;
            }
            expected = T_TABLE_KEY;
            break;
        case O_TABLE_LOAD:
            if (a != T_TABLE_SLOT)
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_TABLE_HAS:
        case O_TABLE_DELETE:
            if (a != T_TABLE_SLOT)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_STRING_LEN:
            if (a != T_STRING)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_STRING_AT:
            if (a != T_STRING || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_STRING_LT:
        case O_STRING_EQ:
            if (a != T_STRING || c != T_STRING)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_STRING_CONCAT:
            if (a != T_STRING || c != T_STRING)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_STRING_SLICE:
            if (a != T_STRING || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_REF_NIL:
            if (reference_payload(in->type) == T_VOID)
            {
                goto bad_type;
            }
            expected = in->type;
            break;
        case O_REF_LOCAL:
            if (reference_payload(in->type) != a || a == T_VOID)
            {
                goto bad_type;
            }
            expected = in->type;
            break;
        case O_REF_LOAD:
            expected = reference_payload(a);
            if (expected == T_VOID)
            {
                goto bad_type;
            }
            break;
        case O_REF_STORE:
            if (reference_payload(a) != c || c == T_VOID)
            {
                goto bad_type;
            }
            break;
        case O_I32_LOCAL:
            expected = T_I32_SLOT;
            break;
        case O_F64_LOCAL:
            expected = T_F64_SLOT;
            break;
        case O_I32_LOAD:
        case O_F64_LOAD:
            if (a != (in->op == O_I32_LOAD ? T_I32_SLOT : T_F64_SLOT))
            {
                goto bad_type;
            }
            expected = in->op == O_I32_LOAD ? T_I32 : T_F64;
            break;
        case O_I32_STORE:
        case O_F64_STORE:
            if (a != (in->op == O_I32_STORE ? T_I32_SLOT : T_F64_SLOT) || c != (in->op == O_I32_STORE ? T_I32 : T_F64))
            {
                goto bad_type;
            }
            break;
        case O_BOOL_LOCAL:
            expected = T_BOOL_SLOT;
            break;
        case O_BOOL_LOAD:
            if (a != T_BOOL_SLOT)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_BIG_LOCAL:
            expected = T_BIG_SLOT;
            break;
        case O_BIG_LOAD:
            if (a != T_BIG_SLOT)
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_BIG_STORE:
            if (a != T_BIG_SLOT || c != T_I64)
            {
                goto bad_type;
            }
            break;
        case O_BOOL_STORE:
            if (a != T_BOOL_SLOT || c != T_BOOL)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_LOCK:
        case O_TABLE_UNLOCK:
            if (a != T_TABLE_BIG)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_STORE:
            if (a != T_TABLE_SLOT || c != T_I64)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_COUNT:
        case O_TABLE_LEN:
        case O_KEYS_LEN:
            if (a != (in->op == O_KEYS_LEN ? T_KEYS : T_TABLE_BIG))
            {
                goto bad_type;
            }
            expected = T_I64;
            break;
        case O_BIG_RANGE:
            if (a != T_I64 || c != T_I64)
            {
                goto bad_type;
            }
            expected = T_BIG_RANGE;
            break;
        case O_STRING_CHAR_RANGE:
            if (a != T_STRING || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_STRING_RANGE;
            break;
        case O_RUNE_TEXT:
            if (a != T_I32)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_STRING_RANGE:
            if (a != T_STRING || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_STRING_RANGE;
            break;
        case O_STRING_SPLICE:
            if (a != T_STRING_RANGE || c != T_STRING)
            {
                goto bad_type;
            }
            expected = T_STRING;
            break;
        case O_TABLE_RANGE:
            if (a != T_TABLE_BIG || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_TABLE_RANGE;
            break;
        case O_TABLE_SPLICE:
            if (a != T_TABLE_RANGE || c != T_TABLE_BIG)
            {
                goto bad_type;
            }
            break;
        case O_TABLE_SLICE:
            if (a != T_TABLE_BIG || c != T_BIG_RANGE)
            {
                goto bad_type;
            }
            expected = T_TABLE_BIG;
            break;
        case O_TABLE_KEYS:
            if (a != T_TABLE_BIG)
            {
                goto bad_type;
            }
            expected = T_KEYS;
            break;
        case O_I32:
            expected = T_I32;
            break;
        case O_F64:
            expected = T_F64;
            break;
        case O_BOOL:
            expected = T_BOOL;
            break;
        case O_STRING:
            expected = T_STRING;
            break;
        case O_COPY:
            if (a == T_I32_SLOT || a == T_F64_SLOT || a == T_BOOL_SLOT || a == T_BIG_SLOT || a == T_AS_ARGS ||
                a == T_AS_SLOT || reference_payload(a) != T_VOID)
            {
                goto bad_type;
            }
            expected = a;
            break;
        case O_BOOL_NOT:
        case O_BOOL_EQ:
            if (a != T_BOOL || (in->op == O_BOOL_EQ && c != T_BOOL))
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_I32_SHL:
        case O_I32_SHR:
        case O_I32_AND:
        case O_I32_OR:
        case O_I32_XOR:
        case O_I32_DIV:
        case O_I32_MOD:
            if (a != T_I32 || c != T_I32)
            {
                goto bad_type;
            }
            expected = T_I32;
            break;
        case O_ADD:
        case O_SUB:
        case O_MUL:
        case O_LT:
        case O_EQ:
            if (a != T_I32 || c != T_I32)
            {
                goto bad_type;
            }
            expected = in->op >= O_LT ? T_BOOL : T_I32;
            break;
        case O_F64_EQ:
        case O_F64_LT:
        case O_F64_LE:
            if (a != T_F64 || c != T_F64)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_FADD:
        case O_FSUB:
        case O_FMUL:
        case O_FDIV:
            if (a != T_F64 || c != T_F64)
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
