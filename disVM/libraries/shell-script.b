# Copyright (c) 2026 bhgv
# EN: Execute Limbo source commands under the normal shell wait and FD rules.
# RU: Исполнение команд Limbo по правилам ожидания и дескрипторов shell.


# EN: Match an explicit .bs path. / RU: Проверить явное расширение .bs.
limboscriptname(path: string): int
{
    return len path >= 3 && path[len path - 3:] == ".bs";
}


# EN: Compile and run path in the borrowed shell namespace. Return (found,
# status); a missing file lets the caller search the next path directory.
# argv contains the original shell spelling. The shell still owns all redirections.
# RU: Собрать и исполнить path в пространстве имён shell. Вернуть (found, status).
# При отсутствии файла продолжить поиск. argv хранит исходное имя команды.
# Перенаправления принадлежат оболочке.
scriptexternal(ctxt: ref Context, path: string, argv: list of string, last: int): (int, string)
{
    mod := load Scriptcmd path;
    if (mod == nil) {
        message := sys->sprint("%r");
        if (nonexistent(message)) {
            return (0, message);
        }
        diagnostic(ctxt, message);
        return (1, message);
    }
    export(ctxt.env.localenv);
    if (last) {
        {
            sys->pctl(Sys->NEWFD, ctxt.keepfds);
            mod->__limbo_script_entry(argv);
            exit;
        } exception message {
        "*" =>
            return (1, message);
        }
    }
    started := chan of int;
    spawn scriptprocess(mod, argv, started, ctxt.keepfds);
    pid := <-started;
    return (1, waitfor(ctxt, pid :: nil));
}


# EN: Acknowledge the real child after file-group setup, then execute it.
# mod/argv are the rooted invocation values; keepfds is the shell's list.
# RU: Подтвердить дочернюю задачу после настройки файлов. mod/argv остаются
# корнями вызова, keepfds принадлежит оболочке.
scriptprocess(mod: Scriptcmd, argv: list of string, started: chan of int, keepfds: list of int)
{
    sys->pctl(Sys->NEWFD, keepfds);
    started <-= sys->pctl(0, nil);
    {
        mod->__limbo_script_entry(argv);
    } exception message {
    "*" =>
        raise "fail: " + message;
    }
}
