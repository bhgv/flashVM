# Copyright (c) 2026 bhgv
# EN: Keep a replacement Dis task paused on separate console pipes until admission.
# RU: Удерживать новую задачу Dis на паузе с отдельными каналами до принятия.

PendingLocal: adt
{
    pid: int; # Candidate entry task, paused on launch.
    key: string; # Private debugger scope of that task and its children.
    input: ref Sys->FD; # Console's write end of the new stdin.
    output: ref Sys->FD; # Console's read end of the new stdout and stderr.
};


# EN: Borrow the image, map and task-side pipe ends until native launch returns PID and key.
# RU: Заимствовать образ, карту и концы каналов задачи до получения PID и ключа.
debuglaunch(sys: Sys, runner: Limboscript, image, symbols: array of byte,
    input, output: ref Sys->FD): (int, string)
{
    started := runner->rundebug(image, symbols, input.fd, output.fd, output.fd);
    (count, parts) := sys->tokenize(started, " ");
    if (count != 2) {
        return (0, nil);
    }
    return (int hd parts, hd tl parts);
}


# EN: Start a candidate with fresh private pipes. Return nil before publishing a failed launch.
# RU: Запустить кандидата с новыми каналами. При отказе вернуть nil до публикации.
preparedebug(sys: Sys, runner: Limboscript, image, symbols: array of byte): ref PendingLocal
{
    input := array[2] of ref Sys->FD;
    output := array[2] of ref Sys->FD;
    if (sys->pipe(input) < 0 || sys->pipe(output) < 0) {
        return nil;
    }
    (pid, key) := debuglaunch(sys, runner, image, symbols, input[1], output[1]);
    if (pid <= 0) {
        return nil;
    }
    return ref PendingLocal(pid, key, input[0], output[0]);
}


# EN: Retire the borrowed run's scope, then reap its direct child PID.
# RU: Завершить задачи заимствованного сеанса, затем дождаться корневого потомка.
retiredebug(control: Processctl, runner: Limboscript, pid: int, key: string)
{
    if (key != "") {
        runner->debugcmd(key, "stop-job 0");
    }
    control->killwait(pid);
}
