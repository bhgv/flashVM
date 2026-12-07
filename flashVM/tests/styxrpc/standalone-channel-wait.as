// Copyright (c) 2026 bhgv
// EN: Verify that movie disposal cancels a blocked receive before retiring the service.
// RU: Проверить отмену ожидающего приёма до освобождения службы при закрытии фильма.


// EN: Hold our own fid and block until the owner cancels this worker.
// RU: Удержать свой fid и ждать, пока владелец не отменит поток.
asinc function waitLocalChannel(token) {
    var port = new Channel(token);
    return port.recv();
}
