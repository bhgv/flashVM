/* FIR v1 semantic effects, independent of the concrete AVM1 lowering.
 * Pure literals represent logical values, not observable allocator calls.
 * External/dynamic operations are conservative until a narrower contract exists. */
#include "fir.h"


unsigned fir_effects(FirOp op)
{
    switch (op)
    {
    case O_ABC_THROW:
    case O_ABC_CATCH:
        return FIR_MAY_THROW;
    case O_REF_NIL:
    case O_REF_LOCAL:
    case O_REF_STORE:
        return FIR_READS_MEMORY | FIR_WRITES_MEMORY | FIR_MAY_THROW;
    case O_REF_LOAD:
        return FIR_READS_MEMORY | FIR_MAY_THROW;
    case O_TABLE_LOCK:
        return FIR_READS_MEMORY | FIR_WRITES_MEMORY | FIR_MAY_THROW | FIR_MAY_SUSPEND;
    case O_TABLE_UNLOCK:
        return FIR_READS_MEMORY | FIR_WRITES_MEMORY | FIR_MAY_THROW;
    case O_STRING_CHAR_RANGE:
    case O_STRING_RANGE:
    case O_TABLE_RANGE:
        return FIR_READS_MEMORY | FIR_MAY_THROW;
    case O_TABLE_SPLICE:
        return FIR_READS_MEMORY | FIR_WRITES_MEMORY | FIR_ALLOCATES | FIR_MAY_THROW;
    case O_STRING_LT:
    case O_STRING_EQ:
    case O_STRING_LEN:
        return FIR_READS_MEMORY;
    case O_STRING_AT:
        return FIR_READS_MEMORY | FIR_MAY_THROW;
    case O_RUNE_TEXT:
    case O_STRING_SPLICE:
    case O_STRING_CONCAT:
    case O_STRING_SLICE:
        return FIR_READS_MEMORY | FIR_ALLOCATES | FIR_MAY_THROW;
    case O_I32_LOCAL:
    case O_F64_LOCAL:
    case O_I32_STORE:
    case O_F64_STORE:
    case O_BIG_LOCAL:
    case O_BIG_STORE:
    case O_BOOL_LOCAL:
    case O_BOOL_STORE:
    case O_AS_LOCAL:
    case O_AS_STORE:
        return FIR_WRITES_MEMORY;
    case O_I32_LOAD:
    case O_F64_LOAD:
    case O_BIG_LOAD:
    case O_BOOL_LOAD:
    case O_AS_LOAD:
    case O_ABC_DEBUG_LOCAL:
        return FIR_READS_MEMORY;
    case O_F64_EQ:
    case O_F64_LT:
    case O_F64_LE:
    case O_BOOL_NOT:
    case O_AS_TO_BOOLEAN:
    case O_AS_ARG:
    case O_ABC_PARAM:
    case O_AS_STRICT_EQ:
    case O_BOOL_EQ:
    case O_I32_AND:
    case O_I32_OR:
    case O_I32_XOR:
    case O_TO_INT:
    case O_BIG_LT:
    case O_BIG_EQ:
    case O_BIG_ADD:
    case O_BIG_SUB:
    case O_BIG_MUL:
    case O_BIG_AND:
    case O_BIG_OR:
    case O_BIG_XOR:
    case O_BIG_NOT:
    case O_BIG_NEG:
    case O_I64:
    case O_I32:
    case O_F64:
    case O_BOOL:
    case O_STRING:
    case O_COPY:
    case O_ADD:
    case O_SUB:
    case O_MUL:
    case O_LT:
    case O_EQ:
    case O_FADD:
    case O_FSUB:
    case O_FMUL:
    case O_FDIV:
    case O_IF:
    case O_JUMP:
    case O_ABC_TRY:
    case O_RETURN:
        return 0;
    case O_TABLE_COUNT:
    case O_TABLE_HAS:
        return FIR_READS_MEMORY | FIR_MAY_THROW;
    case O_TABLE_DELETE:
        return FIR_READS_MEMORY | FIR_WRITES_MEMORY | FIR_MAY_THROW;
    case O_I32_SHL:
    case O_I32_SHR:
    case O_I32_DIV:
    case O_I32_MOD:
    case O_BIG_SHL:
    case O_BIG_SHR:
    case O_BIG_DIV:
    case O_BIG_MOD:
        return FIR_MAY_THROW;
    case O_AS_GLOBAL_GET:
    case O_AS_GLOBAL_SET:
    case O_AS_LOCAL_SET:
    case O_AS_WORKER:
    case O_AS_MEMBER_GET:
    case O_AS_MEMBER_PUT:
    case O_AS_MEMBER_SET:
    case O_AS_MEMBER_CALL:
    case O_AS_MEMBER_ARGS:
    case O_AS_CONSTRUCT:
    case O_ASADD:
    case O_NUMBER:
    case O_CHANNEL:
    case O_RECV:
    case O_TRACE:
    case O_SEND:
    case O_CLOSE:
    default:
        return FIR_ALL_EFFECTS;
    }
}
