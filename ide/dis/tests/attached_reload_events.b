# Copyright (c) 2027 bhgv
# EN: Read native notifications for the attached debugger regression.
# RU: Читать нативные уведомления для теста подключённого отладчика.

# EN: Read acknowledgement, then wait on remote events for explicit step/pause verification.
# RU: Прочитать подтверждение, затем ждать удалённых событий для проверки шага/остановки.
send(operation: int, target: ref Idedebug->Target, point: string,
    edits: list of ref Idedebug->Edit): Idedebug->Reply
{
    owner <-= Idedebug->Request(1, 1, operation, target, point, edits, replies);
    answer := <-replies;
    if (answer.events != nil && answer.status == Idedebug->Ok && answer.attached &&
        answer.diagnostic == nil && answer.builderror == nil &&
        (operation == Idedebug->Pause || operation == Idedebug->Step ||
        operation == Idedebug->Next || operation == Idedebug->Finish)) {
        acknowledged := answer;
        notices := array[256] of byte;
        while (answer.status == Idedebug->Ok && answer.attached &&
            (answer.watch == nil || (operation != Idedebug->Pause && answer.watch.stop == laststop))) {
            require(sys->read(acknowledged.events, notices, len notices) > 0, "missing control completion event");
            owner <-= Idedebug->Request(1, 1, Idedebug->Poll, nil, nil, nil, replies);
            answer = <-replies;
        }
        answer.reloaded = acknowledged.reloaded;
    }
    laststop = nil;
    if (answer.watch != nil) {
        laststop = answer.watch.stop;
    }
    return answer;
}


# EN: Wait without a timer. The stream invalidates snapshots, so wait for an acknowledged stop.
# RU: Ждать без таймера. Поток сообщает об изменении снимка. Повторять до подтверждения остановки.
awaitdisstop(events: ref Sys->FD, answer: Idedebug->Reply): Idedebug->Reply
{
    notices := array[256] of byte;
    while (answer.status == Idedebug->Ok && answer.attached && answer.watch == nil) {
        require(sys->read(events, notices, len notices) > 0, "Dis stop notification lost");
        answer = send(Idedebug->Poll, nil, nil, nil);
    }
    return answer;
}
