# Copyright (c) 2026 bhgv
# EN: Mount volumes through installed Inferno shell commands.
# RU: Смонтировать тома через поставляемые команды Inferno shell.
implement ShellVolumes;
include "sys.m";
include "draw.m";
include "sh.m";
ShellVolumes: module { init: fn(); };
sys: Sys; # Borrowed builtin system module.
sh: Sh; # Borrowed shell module with /dis command search.


# EN: Execute a shell command sequence in its retained namespace and require success.
# RU: Выполнить цепочку команд в пространстве shell и проверить успех.
command(text: string)
{
    status := sh->system(nil, text);
    if (status != "")
        raise "fail: " + text + ": " + status;
}


# EN: Exercise archive sources, database creation and removal of layers from the shell.
# RU: Проверить источники архивов, создание базы и снятие слоёв из оболочки.
init()
{
    sys = load Sys Sys->PATH;
    sh = load Sh Sh->PATH;
    if (sh == nil)
        raise sys->sprint("fail: load sh: %r");
    command("mount loose /vol-directory; cat /vol-directory/guide.txt > directory-output");
    if (sys->open("/vol-directory/guide.txt", Sys->OWRITE) != nil) {
        raise "fail: writable handle through a read-only directory mount";
    }
    command("mount -u /vol-directory");
    command("mount assets.zip /vol-shell; " +
        "cat /vol-shell/sub/guide.txt > archive-output; " +
        "mount /vol-shell/sub /vol-subdirectory; " +
        "cat /vol-subdirectory/guide.txt > archive-directory-output; " +
        "mount -u /vol-subdirectory; " +
        "mount /vol-shell/nested.tar /vol-nested; " +
        "cat /vol-nested/nested.txt > nested-output; " +
        "mount -t sqlite-ro /vol-shell/help.sqlar /vol-embedded; " +
        "cat /vol-embedded/folder/help.txt > embedded-output; " +
        "mount -u /vol-embedded; mount -u /vol-nested; mount -u /vol-shell");
    command("mount -t sqlite shell-state.sqlite /vol-shell; " +
        "echo persisted > /vol-shell/history.txt; " +
        "mount -u /vol-shell; mount -t sqlite-ro shell-state.sqlite /vol-shell; " +
        "cat /vol-shell/history.txt > sqlite-output; mount -u /vol-shell");
    if (sh->system(nil, "mount -t sqlite alias.sqlite /vol-alias >[2]rejected-output") == "")
        raise "fail: mounted a SQLite symlink";
    sys->print("PASS shell volume commands\n");
}
