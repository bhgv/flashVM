# Copyright (c) 2026 bhgv
# EN: Upload an ordinary RAM file or an optional runnable image from mounted sh.
# RU: Загрузить обычный файл в память или запускаемый образ из смонтированной сессии sh.
implement Styxput;
include "sys.m";
include "draw.m";
include "styxupload.m";

Styxput: module {
    init: fn(context: ref Draw->Context, arguments: list of string);
};

# EN: Parse one upload mode, send the file and run the image only with -r.
# RU: Разобрать режим, передать файл и запустить образ только с ключом -r.
init(context: ref Draw->Context, arguments: list of string)
{
    sys := load Sys Sys->PATH;
    args := tl arguments;
    run := args != nil && hd args == "-r";
    files := args != nil && hd args == "-f";
    if (run || files) {
        args = tl args;
    }
    if (len args != 3) {
        raise "fail:usage: styxput [-r | -f] MOUNT FILE NAME";
    }
    upload := load Styxupload Styxupload->PATH;
    if (upload == nil) {
        upload = load Styxupload "/dis/lib/styxupload.dis";
    }
    if (upload == nil) {
        raise sys->sprint("fail:styxput: %r");
    }
    mount := hd args;
    file := hd tl args;
    name := hd tl tl args;
    status: int;
    if (files) {
        status = upload->putramfile(mount, name, file);
    } else {
        status = upload->putfile(mount, name, file);
    }
    if (status < 0) {
        raise "fail:styxput: upload outcome is unconfirmed";
    }
    if (status != 1) {
        raise sys->sprint("fail:styxput: cannot upload %s: %r", file);
    }
    if (run) {
        status = upload->run(mount, name);
        if (status != 1) {
            raise sys->sprint("fail:styxput: launch status %d", status);
        }
    }
}
