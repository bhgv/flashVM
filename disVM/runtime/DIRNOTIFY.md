# Directory notifications

[Русский](DIRNOTIFY.ru.md) · [File dialog](../../ide/as3/FILE_DIALOG.md)

`Dirnotify->watch(folder: ref Sys->FD): ref Sys->FD` subscribes to changes in an already opened native directory. Include `sys.m` and [`dirnotify.m`](../module/dirnotify.m), and load the module through `Dirnotify->PATH`. Open the directory for reading through the ordinary VFS before calling `watch`. The subscription borrows the directory argument for the call and takes its own kernel watch. The caller owns the returned descriptor.

Read the notification descriptor with a one-byte buffer. A positive read invalidates the cached listing. The event can represent several creates, renames, removals, completed writes or metadata changes. It carries no path or file contents. Reopen or enumerate the original VFS directory to retrieve current metadata. An idle read blocks in the host and releases the VM execution turn. Process cancellation interrupts that wait. Closing the descriptor releases the kernel watch.

The Linux implementation covers native directories and their immediate entries. Unsupported providers, union directories and other systems return `nil`. A subscription has the authority of the open directory descriptor. It cannot grant access to an arbitrary host path. Files and folders remain accessible through the original VFS rules. [Implementation](directory_notify.c)

```limbo
sys := load Sys Sys->PATH;
notify := load Dirnotify Dirnotify->PATH;
folder := sys->open("/models", Sys->OREAD);
if (notify != nil && folder != nil) {
    events := notify->watch(folder);
    if (events != nil) {
        changed := array[1] of byte;
        if (sys->read(events, changed, len changed) > 0) {
            sys->print("Refresh /models\\n");
        }
    }
}
```
