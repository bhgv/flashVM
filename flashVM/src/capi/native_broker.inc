/* Copyright (c) 2027 bhgv
 * [GC:] EN: Retire broker targets after a successful native lease group.
 * RU: Снять корни брокера после успешного отзыва группы регистраций.
 */


/* [GC:] EN: The caller owns context. Scan once per committed batch, including
 * bound DisVM methods. Only this heap's dead gates lose their broker pins.
 * Compact in place without allocating, invoking user code or changing order.
 * RU: Вызывающий владеет context. Один проход после фиксации группы, включая
 * методы DisVM. Освободить только корни отозванных функций этой кучи.
 * Сохранить порядок без выделения памяти и вызовов пользовательского кода. */
void fvm_native_lease_retire_exports(FVM_Context *context)
{
#ifdef OS_PORTS
    FVM_ResourceBroker *broker = context->broker;
    if (!broker)
    {
        return;
    }
    Lock guard(broker->sync);
    size_t kept = 0;
    for (size_t i = 0; i < broker->entries.size(); ++i)
    {
        const Entry &entry = broker->entries[i];
        if (entry.owner == context && entry.kind == FVM_FUNCTION_CAPABILITY_KIND)
        {
            FVM_Object *function = static_cast<FVM_Object *>(entry.handle);
            if (fvm_native_lease_function(function) && !fvm_native_lease_active(function))
            {
                fvm_gc_unpin(context, function);
                continue;
            }
        }
        if (kept != i)
        {
            broker->entries[kept] = entry;
        }
        ++kept;
    }
    while (broker->entries.size() > kept)
    {
        broker->entries.pop_back();
    }
#else
    (void)context;
#endif
}
