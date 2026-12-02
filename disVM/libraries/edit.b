# Copyright (c) 2026 bhgv
# EN: Ask the desktop which launched this shell to reveal a source file.
# RU: Попросить запустивший оболочку desktop открыть исходник.
implement Edit;
include "sys.m";
include "draw.m";
include "limboscript.m";

Edit: module {
    init: fn(nil: ref Draw->Context, arguments: list of string);
};


# EN: Resolve one filename in the shell's current Dis namespace and submit it.
# RU: Разрешить один файл в текущем пространстве имён shell и отправить запрос.
init(nil: ref Draw->Context, arguments: list of string)
{
    if (arguments == nil || tl arguments == nil || tl tl arguments != nil) {
        raise "fail: usage: edit file";
    }
    sys := load Sys Sys->PATH;
    desktop := load Limboscript Limboscript->PATH;
    path := hd tl arguments;
    fd := sys->open(path, Sys->OREAD);
    if (fd == nil) {
        raise sys->sprint("fail: edit %s: %r", path);
    }
    (status, info) := sys->fstat(fd);
    if (status < 0 || info.mode & Sys->DMDIR) {
        raise "fail: edit needs a regular file";
    }
    if (desktop == nil || !desktop->edit(sys->fd2path(fd))) {
        raise "fail: no desktop available for edit";
    }
}
