# Copyright (c) 2026 bhgv
# EN: Read FlashVM's published interface and bind the AS code from typed Limbo.
# RU: Чтение интерфейса FlashVM и типизированное связывание с реализацией AS.
implement Reader;
include "sys.m"; # Open the local destination and start the paired player.
include "styxmodule.dis"; # Read raw .module-info from the mounted directory.
include "vfsnative.m"; # Validate the received block and explain its constants by name.
include "catalogue.dis"; # From the provider image before the first round trip.

Reader: module { init: fn(); }; # The local process entry for the paired check.
sys: Sys; # Calls from this dedicated Limbo owner.
Mounted: con "/peer/mounted/catalogue.dis"; # FlashVM's named module directory.

include "named_movie_upload.b";


# EN: Acquire one publication, follow the typed link and save the complete description.
# RU: Получить публикацию, связать типы и сохранить полное описание.
init()
{
    sys = load Sys Sys->PATH; # Get the mounted and local filesystem API.
    loader := load Styxmodule Styxmodule->PATH; # Read the remote metadata without invoking a method.
    loader->init(); # Bind Sys once for the loaded helper.
    native := load Vfsnative Vfsnative->PATH; # Access the shared DIM1 decoder.
    start("flash-interface.swf"); # Upload and start the provider on the other VM.
    data: array of byte; # Own a copy after the remote metadata fid is released.
    for (i := 0; i < 200 && data == nil; ++i) {
        data = loader->readinfo(Mounted); # The SWF publishes its catalog on frame startup.
        if (data == nil) {
            sys->sleep(10); # Yield to the connected FlashVM while it starts.
        }
    }
    (kind, nil, encoding, value) := native->modulesymbol(data, "Step"); # After transfer the constant keeps its name and type.
    module_value := load Catalogue Mounted; # The linked AS method is now an ordinary typed Limbo import.
    if (kind != 'c' || encoding != 'i' || value != "42" || module_value == nil ||
        module_value->add(Catalogue->Step) != 84) {
        raise "FlashVM interface or call differs"; # Leave an unsuccessful run visible to the harness.
    }
    saved := sys->open("flash.module-info", Sys->OWRITE); # Save into the file granted by the launcher.
    if (saved == nil || sys->write(saved, data, len data) != len data) {
        raise sys->sprint("cannot save the FlashVM interface: %r");
    }
    sys->print("PASS FlashVM exported public interface and typed Dis load\n");
}
