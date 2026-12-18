/* Copyright (c) 2026 bhgv
 * EN: Verify real input admission and scheduling around the Player 9 owner commands.
 * RU: Проверить допуск ввода и планирование команд владельца Player 9.
 */

struct SystemRequests
{
    bool allowed;           /* Whether this origin owns debugger privileges. */
    unsigned int panels;    /* Ordered settings requests from the source movie. */
    unsigned int copies;    /* Counted clipboard deliveries. */
    unsigned int exits;     /* Accepted exit requests, without process termination. */
    unsigned int pauses;    /* Accepted pause operations. */
    unsigned int resumes;   /* Accepted resume operations. */
};


/* EN: Compare the exact UTF-8 bytes delivered to the owner.
 * RU: Сравнить точные байты UTF-8, переданные владельцу. */
bool command_text(const FVM_Value &value, const char *expected)
{
    return value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == std::strlen(expected) &&
        !std::memcmp(value.string, expected, std::strlen(expected));
}


/* EN: Accept only the independently expected argument and operation.
 * RU: Принять только ожидаемые операцию и аргумент. */
FVM_Result system_requests(FVM_Context *, FVM_Player9Operation operation,
    size_t count, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    SystemRequests &state = *static_cast<SystemRequests *>(userdata);
    fvm_value_undefined(out);
    if (!count || !command_text(args[0], state.allowed ? "https://system.test/app.swf" : "https://guest.test/app.swf"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (operation == FVM_PLAYER9_SHOW_SETTINGS && count == 2 && state.panels < 2 &&
        command_text(args[1], state.panels ? "privacy" : "default"))
    {
        ++state.panels;
    }
    else if (operation == FVM_PLAYER9_CLIPBOARD_TEXT && count == 2 && command_text(args[1], "копия ✓"))
    {
        ++state.copies;
    }
    else if (operation == FVM_PLAYER9_SYSTEM_EXIT && count == 2 && args[1].type == FVM_VALUE_NUMBER &&
        args[1].number == 257)
    {
        ++state.exits;
    }
    else if (operation == FVM_PLAYER9_SYSTEM_PAUSE && count == 1)
    {
        ++state.pauses;
    }
    else if (operation == FVM_PLAYER9_SYSTEM_RESUME && count == 1)
    {
        ++state.resumes;
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    return state.allowed ? FVM_OK : FVM_UNSUPPORTED;
}


/* EN: Admit observation and explicit resume from the test owner.
 * RU: Разрешить наблюдение и явное возобновление со стороны хоста теста. */
FVM_Result system_container(FVM_Context *, unsigned int op, const char *, const char *name,
    unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return op == FVM_AVM1_EXTERNAL_REGISTER && (!std::strcmp(name, "frameCount") || !std::strcmp(name, "resume")) ?
        FVM_OK : FVM_NOT_FOUND;
}


/* EN: Drive the normal keyboard, movie and timer entry points with an authorized debugger host.
 * RU: Проверить штатные входы клавиатуры, фильма и таймера с разрешённым хостом отладки. */
bool system_commands(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool allowed)
{
    SystemRequests received = {};
    received.allowed = allowed;
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image,
        allowed ? "https://system.test/app.swf" : "https://guest.test/app.swf");
    if (result == FVM_OK)
    {
        result = fvm_player9_set_callback(movie.context, system_requests, &received);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_external_host(movie.context, system_container, 0);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    FVM_Value before, frozen, after, ignored;
    FVM_KeyboardState key = {};
    key.struct_size = sizeof(key);
    key.last_code = key.last_ascii = 'A';
    key.down['A'] = 1;
    unsigned int delivered = 1;
    unsigned long wait = 0;
    int pending = 1;
    const bool commands = result == FVM_OK &&
        fvm_avm1_external_invoke(movie.context, "frameCount", 0, 0, &before) == FVM_OK &&
        before.type == FVM_VALUE_NUMBER &&
        fvm_input_dispatch_keyboard(movie.context, &key, 1) == FVM_OK;
    const bool held = allowed && commands &&
        fvm_input_dispatch_keyboard(movie.context, &key, 1) == FVM_OK &&
        fvm_advance(movie.context, 500) == FVM_OK && movie.advance() == FVM_OK &&
        fvm_avm1_external_invoke(movie.context, "frameCount", 0, 0, &frozen) == FVM_OK &&
        frozen.type == FVM_VALUE_NUMBER && frozen.number == before.number &&
        fvm_timers_poll(movie.context, &delivered) == FVM_OK && delivered == 0 &&
        fvm_timers_next_delay(movie.context, 50, &wait, &pending) == FVM_OK && wait == 50 && !pending &&
        fvm_avm1_external_invoke(movie.context, "resume", 0, 0, &ignored) == FVM_OK;
    const bool schedule = (allowed ? held : commands) &&
        fvm_timers_next_delay(movie.context, 50, &wait, &pending) == FVM_OK && pending &&
        movie.advance() == FVM_OK &&
        fvm_avm1_external_invoke(movie.context, "frameCount", 0, 0, &after) == FVM_OK &&
        after.type == FVM_VALUE_NUMBER && after.number == before.number + 1;
    const bool requests = received.panels == 2 && received.copies == 1 && received.exits == 1 &&
        received.pauses == 1 && received.resumes == (allowed ? 1U : 0U);
    if (!schedule || !requests)
    {
        std::fprintf(stderr, "System commands status %d, schedule %d, settings %u, clipboard %u, exit %u, pause %u, resume %u\n",
            result, schedule, received.panels, received.copies, received.exits, received.pauses, received.resumes);
    }
    const char *const expected[] = {"null clipboard 2007", "clipboard denied 2176",
        "synthetic clipboard denied 2176", "commands 65", "resumed"};
    return movie.match(mode, expected, allowed ? 5 : 4, schedule && requests ? FVM_OK : FVM_ERROR);
}
