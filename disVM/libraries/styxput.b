# Copyright (c) 2026 bhgv
# EN: Upload and optionally run a Dis image from an already mounted sh session.
# RU: Загрузить и по запросу запустить образ Dis из смонтированной сессии sh.
implement Styxput;
include "sys.m";
include "draw.m";
include "styxupload.m";

Styxput: module {
    init: fn(context: ref Draw->Context, arguments: list of string);
};

init(context: ref Draw->Context, arguments: list of string)
{
    sys := load Sys Sys->PATH;
    args := tl arguments;
    run := args != nil && hd args == "-r";
    if (run)
        args = tl args;
    if (len args != 3)
        raise "fail:usage: styxput [-r] MOUNT FILE.dis NAME.dis";
    upload := load Styxupload Styxupload->PATH;
    if (upload == nil)
        upload = load Styxupload "/dis/lib/styxupload.dis";
    if (upload == nil)
        raise sys->sprint("fail:styxput: %r");
    mount := hd args;
    file := hd tl args;
    name := hd tl tl args;
    status := upload->putfile(mount, name, file);
    if (status < 0)
        raise "fail:styxput: upload outcome is unconfirmed";
    if (status != 1)
        raise sys->sprint("fail:styxput: cannot upload %s: %r", file);
    if (run) {
        status = upload->run(mount, name);
        if (status != 1)
            raise sys->sprint("fail:styxput: launch status %d", status);
    }
}
