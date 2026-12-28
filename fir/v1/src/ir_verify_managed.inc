/* Copyright (c) 2026 bhgv
 * EN: Check managed operations and ABC project operands.
 * RU: Проверять управляемые операции и операнды проекта ABC.
 */

        case O_AS_GLOBAL_GET:
        case O_AS_WORKER:
            expected = T_ANY;
            break;
        case O_AS_GLOBAL_SET:
        case O_AS_LOCAL_SET:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            break;
        case O_AS_MEMBER_SET:
            if (a != T_ANY || !c || c > T_ANY)
            {
                goto bad_type;
            }
            break;
        case O_AS_MEMBER_GET:
            if (a != T_ANY || !c || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_MEMBER_PUT:
            if (a != T_ANY || c != T_AS_ARGS || argument_count(m, in->b) != 2)
            {
                goto bad_type;
            }
            break;
        /* EN: ABC selects a method on primitive values as well as object values.
         * RU: В ABC выбор метода доступен у примитивов и объектов. */
        case O_AS_MEMBER_CALL:
            if ((a != T_ANY && !(abc && (a == T_F64 || a == T_STRING || a == T_BOOL))) || (in->b >= 0 && (!c || c > T_ANY)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_ARG:
            if (!a || a > T_ANY || (abc && a != T_F64 && a != T_STRING && a != T_BOOL && a != T_ANY) ||
                (in->b >= 0 && c != T_AS_ARGS) ||
                (m->source_semantics != FIR_ABC_PROJECT && argument_count(m, in->result) < 1))
            {
                goto bad_type;
            }
            expected = T_AS_ARGS;
            break;
        case O_AS_MEMBER_ARGS:
            if ((a != T_ANY && !(abc && (a == T_F64 || a == T_STRING || a == T_BOOL))) ||
                 c != T_AS_ARGS || argument_count(m, in->b) < 1)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_CONSTRUCT:
            if (a != T_ANY || (in->b >= 0 && (c != T_AS_ARGS || argument_count(m, in->b) < 1)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_APPLY_TYPE:
            if (m->source_semantics != FIR_ABC_PROJECT || a != T_ANY || c != T_ANY)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_ARRAY_LITERAL:
        case O_ABC_OBJECT_LITERAL:
        {
            const int entries = operand_count(m, in->a, FIR_LIMIT);
            const int holes = operand_count(m, in->b, FIR_LIMIT);
            if (m->source_semantics != FIR_ABC_PROJECT || entries < 0 || holes < 0 || holes > entries ||
                (in->a >= 0 && a != T_AS_ARGS) || (in->b >= 0 && c != T_AS_ARGS) ||
                (in->op == O_ABC_OBJECT_LITERAL && entries % 2))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        }
        case O_ABC_HASNEXT2:
        case O_ABC_NEXTNAME:
        case O_ABC_NEXTVALUE:
            if (m->source_semantics != FIR_ABC_PROJECT || a != T_AS_SLOT || c != T_AS_SLOT || in->a == in->b)
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_HASNEXT2 ? T_BOOL : T_ANY;
            break;
        case O_AS_LOCAL:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            expected = T_AS_SLOT;
            break;
        case O_AS_STORE:
            if (a != T_AS_SLOT || !c || c > T_ANY)
            {
                goto bad_type;
            }
            break;
        case O_AS_LOAD:
            if (a != T_AS_SLOT)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_LOCAL_REF:
            if (!abc || a != T_AS_SLOT || (m->instructions[m->values[in->a].definition].op != O_AS_LOCAL &&
                                           m->instructions[m->values[in->a].definition].op != O_ABC_CAPTURE_REF))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_TYPED_LOCAL_REF:
            if (!abc || !fir_abc_name(in->text) ||
                !(a == T_AS_SLOT || (a == T_BOOL_SLOT && !strcmp(in->text, "Boolean")) ||
                  (a == T_F64_SLOT && !strcmp(in->text, "Number"))))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_APPLY:
            if (!abc || a != T_ANY || (in->b >= 0 && (c != T_AS_ARGS || argument_count(m, in->b) < 1)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_TASK_CLOSURE:
        case O_ABC_TASK_CAPTURES:
            if (!abc || (in->op == O_ABC_TASK_CLOSURE && (a != T_ANY || !fir_abc_member_name(in->text))))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_CAPTURE_REF:
            if (!abc || a != T_ANY)
            {
                goto bad_type;
            }
            expected = T_AS_SLOT;
            break;
        case O_AS_LT:
        case O_AS_GT:
        case O_AS_LE:
        case O_AS_GE:
        case O_AS_EQ:
        case O_AS_STRICT_EQ:
            if (!a || !c || a > T_ANY || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_ASADD:
            if (!a || !c || a > T_ANY || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_AS_MOD:
        case O_AS_BITAND:
        case O_AS_BITOR:
        case O_AS_BITXOR:
        case O_AS_SHL:
        case O_AS_SHR:
        case O_AS_USHR:
            if (!a || !c || a > T_ANY || c > T_ANY)
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
        case O_ABC_FUNCTION:
        case O_ABC_BOUND:
            if (!abc || !(in->op == O_ABC_FUNCTION ? fir_abc_name(in->text) :
                fir_abc_member_reference(in->text) || (*in->text == FIR_ABC_OPEN_REFERENCE && fir_abc_member(in->text))))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_NUMBER:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            expected = T_F64;
            break;
        case O_AS_TO_BOOLEAN:
            if (!a || a > T_ANY)
            {
                goto bad_type;
            }
            expected = T_BOOL;
            break;
        case O_CHANNEL:
            if (!m->channels)
            {
                return fail(error, cap, "channels require requires flashvm.channels");
            }
            expected = T_CHANNEL;
            break;
        case O_RECV:
            if (a != T_CHANNEL || !m->channels)
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_SEND:
            if (a != T_CHANNEL || c < T_I32 || c > T_ANY || !m->channels)
            {
                goto bad_type;
            }
            break;
        case O_CLOSE:
            if (a != T_CHANNEL || !m->channels)
            {
                goto bad_type;
            }
            break;
        case O_TRACE:
            if (!a || a == T_CHANNEL || a >= T_TABLE_BIG)
            {
                goto bad_type;
            }
            break;
        case O_IF:
            if (a != T_BOOL)
            {
                goto bad_type;
            }
            break;
        case O_ABC_PARAM:
            if (!abc || in->integer < 1 || in->integer > FIR_ABC_PARAMETER_REGISTERS)
            {
                goto bad_type;
            }
            expected = in->type == T_ANY ? T_ANY : T_F64;
            break;
        case O_ABC_DEBUG_LOCAL:
            if (!abc || (a != T_AS_SLOT && a != T_F64_SLOT && a != T_BOOL_SLOT) ||
                !fir_abc_name(in->text) || strchr(in->text, '.'))
            {
                goto bad_type;
            }
            break;
        case O_ABC_CALL:
        case O_ABC_CALL_VOID:
        case O_ABC_METHOD:
            if (!abc || !(in->op == O_ABC_METHOD ? fir_abc_member_reference(in->text) ||
                fir_abc_native_result(fir_abc_member(in->text)) ||
                (*in->text == FIR_ABC_OPEN_REFERENCE && fir_abc_member(in->text)) : fir_abc_name(in->text)) ||
                (in->a >= 0 && (a != T_AS_ARGS || argument_count(m, in->a) < 1 ||
                    !abc_argument_types(m, in->a, 0))))
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_CALL_VOID ? T_VOID : in->type == T_ANY ? T_ANY : T_F64;
            break;
        case O_ABC_NULLISH:
            if (!abc || (strcmp(in->text, "null") && strcmp(in->text, "undefined")))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_STATIC_GET:
        case O_ABC_STATIC_SET:
        case O_ABC_STATIC_CALL:
        case O_ABC_STATIC_VOID:
            if (!abc || a != T_ANY || m->values[in->a].definition < 0 ||
                m->instructions[m->values[in->a].definition].op != O_AS_GLOBAL_GET ||
                !fir_abc_member_name(in->text) ||
                (in->op == O_ABC_STATIC_SET ? !fir_abc_accepts(0, 0, c) :
                    in->b >= 0 && (c != T_AS_ARGS || argument_count(m, in->b) < 1 ||
                        !abc_argument_types(m, in->b, 0))))
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_STATIC_GET || in->op == O_ABC_STATIC_CALL ? T_ANY : T_VOID;
            break;
        case O_ABC_COERCE:
        case O_ABC_AS_TYPE:
        case O_ABC_IS_TYPE:
            if (!abc || !fir_abc_accepts(0, 0, a) || !fir_abc_name(in->text))
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_IS_TYPE ? T_BOOL :
                in->op == O_ABC_COERCE && !strcmp(in->text, "String") ? T_STRING : T_ANY;
            break;
        case O_ABC_IN:
        case O_ABC_INSTANCE_OF:
        case O_ABC_IS_TYPE_LATE:
        case O_ABC_AS_TYPE_LATE:
            if (!abc || !fir_abc_accepts(0, 0, a) || !fir_abc_accepts(0, 0, c))
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_AS_TYPE_LATE ? T_ANY : T_BOOL;
            break;
        case O_ABC_GET:
        case O_ABC_SET:
        {
            if (in->op == O_ABC_GET && abc && !strcmp(in->text, FIR_ABC_THIS_OPERAND))
            {
                expected = T_ANY;
                break;
            }
            const FirAbcMember *member = fir_abc_member(in->text);
            const unsigned operation = in->op == O_ABC_GET ? FIR_ABC_READ : FIR_ABC_WRITE;
            const FirType type = member ? member->result : in->type == T_F64 ? T_F64 : T_ANY;
            if (!abc || !(member ? (member->flags & operation) != 0 : fir_abc_member_reference(in->text)) ||
                (in->op == O_ABC_SET && (member && !(member->flags & FIR_ABC_EVENT_PAYLOAD && type == T_ANY) ?
                    a != type : !fir_abc_accepts(0, 0, a))))
            {
                goto bad_type;
            }
            expected = in->op == O_ABC_GET ? type : T_VOID;
            break;
        }
        case O_ABC_INVOKE:
        {
            const FirAbcMember *member = fir_abc_member(in->text);
            const int count = in->b < 0 || c == T_AS_ARGS ? argument_count(m, in->b) : -1;
            const unsigned flags = member ? member->flags : 0;
            if (!abc || count < 0 || !abc_argument_types(m, in->b, flags) ||
                (in->a >= 0) != ((flags & FIR_ABC_GRAPHICS) != 0))
            {
                goto bad_type;
            }
            if (!(member ? (flags & FIR_ABC_INVOKE) && fir_abc_arity(member, (unsigned)count) :
                  fir_abc_member_reference(in->text) ||
                    (!strcmp(in->text, FIR_ABC_SUPER_OPERAND) && count > 0)))
            {
                goto bad_type;
            }
            if (in->a >= 0)
            {
                const FirInstruction *receiver = &m->instructions[m->values[in->a].definition];
                if (receiver->op != O_ABC_GET || strcmp(receiver->text, "graphics"))
                {
                    goto bad_type;
                }
            }
            break;
        }
        case O_ABC_TRY:
            if (!abc)
            {
                goto bad_type;
            }
            break;
        case O_ABC_CATCH:
            if (!abc || (in->text[0] && !fir_abc_name(in->text)))
            {
                goto bad_type;
            }
            expected = T_ANY;
            break;
        case O_ABC_THROW:
            if (!abc || !fir_abc_accepts(0, 0, a))
            {
                goto bad_type;
            }
            break;
        case O_RETURN:
            if (a != T_VOID && !(abc && fir_abc_accepts(0, 0, a)) && (!m->avm1_frame || a > T_ANY))
            {
                goto bad_type;
            }
            break;
