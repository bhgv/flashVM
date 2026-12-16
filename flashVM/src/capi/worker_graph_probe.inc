/* Copyright (c) 2026 bhgv
 * [GC:] EN: Check implicit worker slot graphs without creating any transfer leases.
 * RU: Проверить графы неявных слотов потока без создания передаваемых аренд.
 */


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_value_probe(FVM_Context *context, const FVM_Value &value, FVM_ExecutionWorkScope &work,
                                  const fvm_avm2::WorkerGraphCapture *arrays, const FVM_GraphSlotReader *slots)
{
    try
    {
        FVM_NativeCallGuard guard(context);
        const FVM_GraphSlotReader reader = {NULL, NULL, NULL, false, false, arrays};
        capture(context, value, slots ? slots : &reader, &work);
        return FVM_OK;
    }
    catch (const Failure &failure)
    {
        return failure.result == FVM_INVALID_ARGUMENT ? FVM_UNSUPPORTED : failure.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
