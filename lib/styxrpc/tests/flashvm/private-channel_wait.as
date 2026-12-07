// Copyright (c) 2026 bhgv
// EN: Hold a private enrollment while a worker waits for the peer to disconnect.
// RU: Удерживать частное подключение в рабочем потоке до отключения партнёра.


// EN: Wait on a fresh fid so the movie can still query its own fid for waiters.
// RU: Ждать на новом fid, пока фильм опрашивает число ожидающих через свой fid.
asinc function waitPrivateChannel(token) {
    var port = new Channel(token);
    return port.recv();
}
