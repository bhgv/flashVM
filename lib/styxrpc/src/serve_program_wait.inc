/* Copyright (c) 2026 bhgv
 * EN: Restrict synchronous reverse progress to the module slot's native program tree.
 * RU: Ограничить встречное обслуживание при синхронном вызове нативным деревом программ.
 */


/* EN: Exclude dynamic callback and image generations from the native program ID range.
 * RU: Исключить поколения образов и колбэков из диапазона нативного дерева. */
static int native_program(uint64_t id)
{
    return id > STYXRPC_SLOT_PROGRAM_ID && id - STYXRPC_SLOT_PROGRAM_ID < STYXRPC_TREE_CHILDREN;
}


/* EN: Identify a real callback tree Qid, excluding services and mounted image generations.
 * RU: Опознать настоящий Qid дерева колбэков, исключив сервисы и поколения образов. */
static int callback_route(const StyxRpcServer *server, uint64_t id)
{
    return server->tree == &styxrpc_module_slot_tree && id >= STYXRPC_NODE_ID_FIRST &&
        id <= UINT32_MAX && !native_program(id);
}


/* EN: Check metadata or I/O routing during a restricted turn. Root metadata is harmless.
 * RU: Проверить путь метаданных или ввода-вывода в ограниченном такте. Метаданные корня допустимы. */
static int wait_route(const StyxRpcServer *server, uint64_t id)
{
    return !server->program_only || !id || native_program(id) ||
        (server->owner_wait && callback_route(server, id));
}


/* EN: Close one exact cookie when running in its ordinary owner phase.
 * RU: Закрыть точный курсор в обычной фазе работы владельца. */
static void close_tree_fid(TreeFid *fid)
{
    styxrpc_file_close(&fid->file);
    free(fid);
}


/* EN: Retire deferred closures outside the nested native program turn.
 * RU: Завершить отложенные закрытия вне вложенного нативного такта. */
static void drain_clunks(StyxRpcServer *server)
{
    while (server->deferred)
    {
        TreeFid *fid = server->deferred;
        server->deferred = fid->next;
        close_tree_fid(fid);
    }
}


/* EN: Save the outer wait mode while moving one turn of the allowed routes.
 * RU: Сохранить внешний режим ожидания при одном такте допустимых маршрутов. */
static int restricted_step(StyxRpcServer *server, int timeout_ms, int owner)
{
    if (!server || active || server->tree != &styxrpc_module_slot_tree ||
        !((StyxRpcModuleSlot *)server->context)->programs || server->control_only || timeout_ms < 0)
    {
        return 0;
    }
    int restricted = server->program_only;
    int callbacks = server->owner_wait;
    server->program_only = 1;
    server->owner_wait = owner;
    int ready = styxrpc_server_step_for(server, timeout_ms);
    server->owner_wait = callbacks;
    server->program_only = restricted;
    return ready;
}


/* EN/RU: See serve.h. / См. serve.h. */
int styxrpc_server_program_step_for(StyxRpcServer *server, int timeout_ms)
{
    return restricted_step(server, timeout_ms, 0);
}


/* EN/RU: See serve.h. / См. serve.h. */
int styxrpc_server_owner_step_for(StyxRpcServer *server, int timeout_ms)
{
    return restricted_step(server, timeout_ms, 1);
}
