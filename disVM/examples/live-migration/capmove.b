# Copyright (c) 2026 bhgv
# EN: Keep a typed Styx variable and a Terminal.Session across migration.
# RU: Сохранить типизированную переменную Styx и Terminal.Session при переносе.
implement CapabilityMigration;
include "terminal.m";

CapabilityMigration: module { init: fn(); };


# EN: Exercise the original integer cell and a duplex Terminal VFS stream after moving.
# RU: После переноса использовать исходную ячейку и двусторонний VFS-поток Terminal.
init()
{
    sys := load Sys Sys->PATH;
    api := load Vfsexport Vfsexport->PATH;
    term := load Terminal "./terminal.dis";
    if (api == nil || term == nil) {
        raise sys->sprint("capability modules unavailable: %r");
    }
    term->init();
    variable := api->intvar(-49);
    vars := api->overlay(nil, variable, "/counter", Vfsexport->Read | Vfsexport->Write, 0);
    root := api->capture("/.fd/3", 0, Vfsexport->Read | Vfsexport->Write);
    if (variable == nil || vars == nil || root == nil ||
        api->mount(vars, "/.var", 0, 0) != 0 || api->mount(vars, "/.vfs", 0, 0) != 0) {
        raise sys->sprint("capability setup failed: %r");
    }
    session := term->connect(root, ".", ".");
    prefix := array[2] of byte;
    if (session == nil || sys->read(session.recv, prefix, len prefix) != len prefix || string prefix != "AB") {
        raise sys->sprint("terminal unavailable before migration: %r");
    }
    sys->print("mounted capabilities ready\n");
    total := 0;
    for (i := 0; i < 2000000; i++) {
        total += 3;
    }
    (ok, before) := api->intget(variable);
    changed := api->intset(variable, -257);
    if (!ok || before != -49 || changed != 1) {
        sys->print("typed Styx cell returned status=%d, value=%d, changed=%d: %r\n", ok, before, changed);
        raise "typed scalar link did not reach the original cell";
    }
    number := sys->open("/.prog/.self/.var/counter", Sys->OREAD);
    cell := array[4] of byte;
    if (number == nil || sys->read(number, cell, len cell) != len cell ||
        cell[0] != byte 255 || cell[1] != byte 255 || cell[2] != byte 254 || cell[3] != byte 255) {
        sys->print("original scoped Styx cell is unavailable: %r\n");
        raise "numbered scope and typed cell no longer share an identity";
    }
    data := sys->open("/.vfs/counter", Sys->OREAD);
    if (data == nil || sys->read(data, cell, len cell) != len cell || cell[2] != byte 254) {
        raise "source VFS mount is unavailable";
    }
    if (total != 6000000 || session.recv != session.send ||
        sys->read(session.recv, prefix, len prefix) != len prefix || string prefix != "CD") {
        sys->print("terminal cursor returned %s for %d: %r\n", string prefix, total);
        raise sys->sprint("terminal stream did not resume: %r");
    }
    if (sys->open("/.prog/.self/.fd/" + string session.recv.fd, Sys->OREAD) != nil) {
        raise "private capability descriptor became publicly discoverable";
    }
    output := term->open(session, ".", Sys->OWRITE);
    if (output == nil || sys->write(output, array of byte "OK", 2) != 2) {
        sys->print("original terminal peer is unavailable: %r\n");
        raise sys->sprint("granted terminal stream cannot be reopened: %r");
    }
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "shared typed capability\n") != 24) {
        raise "cannot report capabilities";
    }
}
