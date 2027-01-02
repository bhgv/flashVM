# AS2 file.readEvent()

[Русский](STYX_RPC_FILE_READEVENT.ru.md) · [File methods](STYX_RPC_OS.md) ·
[Worker VFS](ASINC_VFS.md) · [Native adapter](../src/styxrpc/os_file_data.c)

Call without arguments on an open watchable file in an AS2 asinc or
Async.run worker. Wait for one byte without the ordinary data timeout.
Return a Number from 0 to 255 and advance the file offset by one when a
byte is confirmed; return undefined at EOF. Rejected transfers follow
the managed file-error contract. The call is invalid on the movie owner,
a closed file or with arguments; offsets obey the ordinary file limit.
Cancellation flushes the pending read, closes the exact fid and fails the
task. Do not retry on ordinary files or on the same cancelled fid.

```actionscript
asinc function listen(path) {
    var events = vfs.open(path);
    while (events.readEvent() == 1) {
        trace("scene changed");
    }
    events.close();
}
```

For the dedicated debugger event streams, byte 1 is a notification, not
snapshot data. Read the current snapshot through a different fid.
[SDK](../../lib/styxrpc/reference/vfs_file_watch_byte.md).
