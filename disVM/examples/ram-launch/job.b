# Copyright (c) 2026 bhgv
# EN: Run in the owner's namespace and read the executing image from its VFS.
# RU: Запуститься в пространстве владельца и прочитать исполняемый образ из VFS.
implement Ramjob;
include "sys.m";
include "launchcontext.m";

Ramjob: module { init: fn(); };

payload := "upload-fixture-marker-1234567"; # Acceptance fixture expands this initialized string in the large image.

init()
{
    sys := load Sys Sys->PATH;
    context := load Launchcontext Launchcontext->PATH;
    image := sys->open("/" + context->name(), Sys->OREAD);
    resource := sys->open("/provider-only.txt", Sys->ORDWR);
    data := array[16] of byte;
    if (image == nil || sys->read(image, data, len data) != len data)
        raise "missing uploaded image";
    (status, info) := sys->fstat(image);
    if (status < 0 || (info.length >= big 9437184 &&
        (len payload != 9437184 || payload[len payload-1] != 'L')))
        raise "uploaded image lost its initialized string data";
    if (resource == nil || sys->read(resource, data, len data) != 10 ||
        string data[0:9] != "owner RAM" || int data[9] < '0' || int data[9] >= '9')
        raise "missing uploaded image or owner resource";
    data[9] = byte (int data[9] + 1);
    if (sys->seek(resource, big 0, Sys->SEEKSTART) != big 0 || sys->write(resource, data, 10) != 10)
        raise "cannot update owner resource";
}
