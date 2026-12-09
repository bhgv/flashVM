/* Copyright (c) 2026 bhgv
 * EN: Parse private debugger endpoints and transfer them before owner startup.
 * RU: Разбирать параметры закрытых каналов отладки и передавать их до запуска задач.
 */
#include "debugger/mounted_reload.h"


/* EN: Borrow argv and descriptors until startup takes ownership.
 * RU: Заимствовать argv и дескрипторы до передачи при запуске. */
typedef struct DebugLaunch
{
    int input;          /* Command input, or -1. */
    int output;         /* Reply output when input is present. */
    int events;         /* Optional distinct notice socket, or -1. */
    int fdarg;          /* Original index of input, followed by output. */
    int eventarg;       /* Original index of the optional event socket argument. */
    int at_entry;       /* Request the initial root instruction boundary. */
    const char *path;   /* Borrowed local socket pathname. */
} DebugLaunch;


/* EN: Read argv[1] and its operands. Return consumed count, zero for other options, -1 for an error.
 * RU: Прочитать argv[1] и аргументы. Вернуть число ключей, ноль для другого ключа или -1 при ошибке. */
static int debug_option(DebugLaunch *debug, int argc, char **argv, int offset)
{
    if (!strcmp(argv[1], "--debug-fds"))
    {
        size_t input;
        size_t output;
        if (debug->path || debug->input >= 0 || argc < 4 || !runtime_extent(argv[2], &input) ||
            !runtime_extent(argv[3], &output) || input < 3 || output < 3 || input == output)
        {
            fprintf(stderr, "--debug-fds requires separate private input/output FDs >=3\n");
            return -1;
        }
        debug->input = (int)input;
        debug->output = (int)output;
        debug->fdarg = offset + 2;
        return 3;
    }
    if (!strcmp(argv[1], "--debug-events"))
    {
        size_t events;
        if (debug->events >= 0 || argc < 3 || !runtime_extent(argv[2], &events) || events < 3)
        {
            fprintf(stderr, "--debug-events requires one connected stream FD >=3\n");
            return -1;
        }
        debug->events = (int)events;
        debug->eventarg = offset + 2;
        return 2;
    }
    if (!strcmp(argv[1], "--debug"))
    {
        if (debug->path || debug->input >= 0 || argc < 3)
        {
            fprintf(stderr, "--debug requires one new local socket pathname\n");
            return -1;
        }
        debug->path = argv[2];
        return 2;
    }
    if (!strcmp(argv[1], "--debug-at-entry"))
    {
        debug->at_entry = 1;
        return 1;
    }
    return 0;
}


/* EN: Validate dependencies after reading all flags, independent of their order.
 * RU: Проверить зависимости после чтения всех ключей, независимо от их порядка. */
static int debug_launch_valid(const DebugLaunch *debug)
{
    if (dvm_migration_source_enabled && !debug->path && debug->input < 0)
    {
        fprintf(stderr, "disvm: --migration-source requires a private debugger endpoint\n");
        return 0;
    }
    if (debug->events >= 0 && debug->input < 0)
    {
        fprintf(stderr, "disvm: --debug-events requires --debug-fds\n");
        return 0;
    }
    if (debug->at_entry && !debug->path && debug->input < 0)
    {
        fprintf(stderr, "disvm: --debug-at-entry requires a private debugger endpoint\n");
        return 0;
    }
    return 1;
}


/* EN: Start the transport, consuming the original FDs only after successful duplication.
 * Configure application replacement for an ordinary mount or re-exec for a direct launch.
 * RU: Запустить транспорт и закрыть исходные FD после успешного дублирования.
 * Настроить замену приложения в обычном маунте или re-exec для прямого запуска. */
static int start_debug_launch(const DebugLaunch *debug, int argc, char **argv, int reload,
                              const DVM_LaunchHandoff *mounted)
{
    if (debug->input >= 0)
    {
        if ((reload || mounted) && !dvm_debug_reload_configure(argc, argv, debug->fdarg, debug->eventarg, mounted))
        {
            fprintf(stderr, "cannot retain mounted debugger restart environment\n");
            return 0;
        }
        if (!dvm_debug_start_fds(debug->input, debug->output, debug->events))
        {
            dvm_debug_mounted_dispose();
            fprintf(stderr, "cannot start private debugger pipes\n");
            return 0;
        }
        close(debug->input);
        close(debug->output);
        if (debug->events >= 0)
        {
            close(debug->events);
        }
    }
    else if (debug->path)
    {
        if (!dvm_debug_start(debug->path))
        {
            fprintf(stderr, "cannot start private debugger socket: %s\n", debug->path);
            return 0;
        }
    }
    else if (!dvm_debug_start_local())
    {
        fprintf(stderr, "cannot initialize the local debugger registry\n");
        return 0;
    }
    if (debug->at_entry)
    {
        dvm_debug_pause_entry();
    }
    return 1;
}
