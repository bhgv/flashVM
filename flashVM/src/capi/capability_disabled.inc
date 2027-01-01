/* Copyright (c) 2027 bhgv
 * EN: Keep the broker ABI available in builds without platform sockets.
 * RU: Сохранить ABI брокера в сборках без системных сокетов.
 */


/* EN: Function export is disabled without platform sockets/threads.
 * RU: Без транспорта экспорт функций отключён. */
bool fvm_function_transfer_enabled(FVM_Context *)
{
    return false;
}


/* EN: No callable proxy can be created by this configuration.
 * RU: Прокси недоступны. */
bool fvm_function_is_proxy(FVM_Object *)
{
    return false;
}


/* EN: Report unavailable function authority export.
 * RU: Экспорт функции недоступен. */
FVM_Result fvm_function_capability_export(FVM_Context *, FVM_Object *, fvm_detail::string &)
{
    return FVM_UNSUPPORTED;
}


/* EN: Report unavailable function authority import.
 * RU: Импорт функции недоступен. */
FVM_Result fvm_function_capability_import(FVM_Context *, const char *, FVM_Object **)
{
    return FVM_UNSUPPORTED;
}


/* EN: No service thread can hold the source heap in this configuration.
 * RU: Служебного потока нет. Куча у хоста. */
FVM_Result fvm_function_context_quiesce(FVM_Context *)
{
    return FVM_OK;
}


/* EN: [GC:] No function export roots exist without platform transport.
 * RU: Нет корней экспорта функций. */
void fvm_function_context_cleanup(FVM_Context *)
{
}


/* EN: Report unavailable live function transfer policy.
 * RU: Настройка экспорта недоступна. */
extern "C" FVM_Result fvm_context_function_transfer(FVM_Context *, int)
{
    return FVM_UNSUPPORTED;
}


/* EN: No authority-owned function roots can be revoked without platform transport.
 * RU: Нет корней для отзыва. */
extern "C" FVM_Result fvm_context_function_revoke(FVM_Context *, FVM_Object *)
{
    return FVM_UNSUPPORTED;
}


/* EN: Report unavailable original-heap service ownership.
 * RU: Передача кучи недоступна. */
extern "C" FVM_Result fvm_context_function_serve(FVM_Context *, int)
{
    return FVM_UNSUPPORTED;
}


/* Define FVM_ResourceBroker struct and its representation. */
struct FVM_ResourceBroker
{
};


/* EN: Clear a valid out parameter and return unsupported.
 * RU: Очистить допустимый out и вернуть отказ. */
extern "C" FVM_Result fvm_broker_start(const char *, const char *, unsigned short, FVM_ResourceBroker **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


/* EN: [GC:] Validate diagnostics arguments when the build has no network broker adapter.
 * RU: Проверить указатели b и out. Счётчики недоступны. */
extern "C" FVM_Result fvm_broker_stats(FVM_ResourceBroker *b, FVM_BrokerStats *out)
{
    return !b || !out ? FVM_INVALID_ARGUMENT : FVM_UNSUPPORTED;
}


/* EN: No available port.
 * RU: Вернуть ноль при отсутствии порта. */
extern "C" unsigned short fvm_broker_port(FVM_ResourceBroker *)
{
    return 0;
}


/* EN: No broker to retain.
 * RU: Удержание недоступно. */
extern "C" FVM_Result fvm_broker_retain(FVM_ResourceBroker *)
{
    return FVM_UNSUPPORTED;
}


/* EN: No service thread to stop.
 * RU: Нет потока для остановки. */
extern "C" void fvm_broker_stop(FVM_ResourceBroker *)
{
}


/* EN: No broker to release.
 * RU: Нет ресурсов для освобождения. */
extern "C" void fvm_broker_release(FVM_ResourceBroker *)
{
}


/* EN: Resource export is unavailable.
 * RU: Экспорт ресурса недоступен. */
FVM_Result fvm_capability_export(FVM_Context *, FVM_Object *, fvm_detail::string &)
{
    return FVM_UNSUPPORTED;
}


/* EN: Resource import is unavailable.
 * RU: Импорт ресурса недоступен. */
FVM_Result fvm_capability_import(FVM_Context *, const char *, unsigned long, FVM_Object **)
{
    return FVM_UNSUPPORTED;
}
