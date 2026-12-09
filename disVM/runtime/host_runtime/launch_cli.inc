/* Copyright (c) 2026 bhgv
 * EN: Select the host launch protocol and enable CLI diagnostics before starting owners.
 * RU: Выбрать протокол запуска и включить диагностику до запуска владельцев VM.
 */


/* EN/RU: Ordinary CLI boot with no preauthorized handoff; forwards argc/argv.
 * Обычный CLI-запуск без переданного handoff; передаёт argc/argv. */
int main(int argc, char **argv)
{
    ide_native_report_start("DisVM", IDE_REPORT_NATIVE_DIS, IDE_REPORT_THREADS_DIS);
    dvm_instruction_profile_start();
    dvm_function_profile_start();
#ifdef DVM_TERMINAL_LAUNCH
    const char *profile = getenv(STYXRPC_DIAGNOSTICS_ENV);
    if (profile && !strcmp(profile, "1"))
    {
        styxrpc_call_diagnostics_enable("disvm");
    }
    extern int dvm_terminal_launch_cli(int, char **);
    extern int dvm_styx_mount_cli(int, char **);
    extern int dvm_styx_serve_cli(int, char **);
    extern int dvm_styx_library_cli(int, char **);
    extern int dvm_styx_local_pair_cli(int, char **);
    extern int dvm_styx_flashvm_cli(int, char **);
    if (argc > 1 && !strcmp(argv[1], "--styx-flashvm-serve-fd"))
    {
        return dvm_styx_flashvm_cli(argc, argv);
    }
    if (argc > 1 && !strcmp(argv[1], "--styx-local-pair"))
    {
        return dvm_styx_local_pair_cli(argc, argv);
    }
    if (argc > 1 && (!strcmp(argv[1], "--styx-library-serve-fd") || !strcmp(argv[1], "--styx-library-serve-tcp")))
    {
        return dvm_styx_library_cli(argc, argv);
    }
    if (argc > 1 && (!strcmp(argv[1], "--styx-serve-fd") || !strcmp(argv[1], "--styx-serve-tcp")))
    {
        return dvm_styx_serve_cli(argc, argv);
    }
    if (argc > 1 && (!strcmp(argv[1], "--styx-mount-fd") || !strcmp(argv[1], "--styx-mount-tcp") ||
        !strcmp(argv[1], "--styx-mount-unix")))
    {
        return dvm_styx_mount_cli(argc, argv);
    }
    if (argc > 1 && !strcmp(argv[1], "--terminal-launch-fd"))
    {
        return dvm_terminal_launch_cli(argc, argv);
    }
#endif
    return dvm_runtime_main_with_handoff(argc, argv, NULL);
}
