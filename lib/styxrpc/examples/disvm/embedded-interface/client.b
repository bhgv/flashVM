# Copyright (c) 2026 bhgv
# EN: Compile against the binary, then call a local or mounted implementation.
# RU: Собрать по образу Dis и вызвать локальную или смонтированную реализацию.
implement Client;
include "sys.m"; # The standard system declarations for mode selection and output.
include "vfsnative.m"; # The runtime's metadata decoder and local anchor.
include "styxmodule.dis"; # Use the compiled declaration of the generic loader.
include "catalogue.dis"; # The client build needs only the compiled target image.
Client: module { init: fn(); }; # Export the Dis process entry point.


# EN: Verify both named reflection and the compiler's static import contract.
# RU: Проверить поиск по именам и статический интерфейс импорта компилятора.
init()
{
    sys := load Sys Sys->PATH; # Connect to standard system operations.
    natives := load Vfsnative Vfsnative->PATH; # Reflect a held local or remote description.
    loader := load Styxmodule Styxmodule->PATH; # Acquire and inspect mounted directories.
    Held: import loader; # Resolve ADT methods through the loaded Styxmodule.
    loader->init(); # Initialize the helper's Sys binding.
    path := "catalogue.dis"; # Local image when the process runs without a peer.
    info: array of byte; # The same format is accepted from either source.
    held: ref Held; # Keep a live load request until the call finishes.
    (remote, nil) := sys->stat("/peer/mounted/catalogue.dis"); # Detect the example's configured remote provider.
    (local, nil) := sys->stat(path); # The local run keeps the compiled target available here.
    if (remote == 0) {
        path = "/peer/mounted/catalogue.dis"; # Use the mounted interface and compiled signatures.
        info = loader->readinfo(path); # Read the C provider's immutable description.
    } else if (local == 0) {
        anchor := natives->scalarloadanchor(path); # Hold the original local module data.
        info = natives->moduleinfo(anchor); # Copy the compiled interface from that anchor.
    } else {
        awaitlive(sys); # The peer can finish starting its application after the transport mounts.
        held = loader->bind("/peer", "catalogue.dis"); # Submit a relative path and pin one generation.
        path = held.directory; # Use that exact retained directory for typed load.
        info = held.description(); # Use the same generation for named inspection.
    }

    (name, declaration) := natives->moduledeclaration(info); # Get the complete public module block.
    (kind, nil, encoding, step) := natives->modulesymbol(info, "Step"); # Get an evaluated int.
    (typekind, entry, nil, nil) := natives->modulesymbol(info, "Entry"); # Lookup the ADT by its exported name.
    (subkind, nil, nil, initial) := natives->modulesymbol(info, "Entry.Initial"); # Get a qualified constant.
    (fnkind, fnsource, nil, nil) := natives->modulesymbol(info, "add"); # Find the declaration used for linking.
    if (name != "Catalogue" || declaration == nil || kind != 'c' || encoding != 'i' || step != "42" ||
        typekind != 't' || entry == nil || subkind != 'c' || initial != "7" || fnkind != 'f' || fnsource == nil) {
        raise "incorrect catalogue description"; # Preserve service success only after each lookup agrees.
    }

    Entry: import Catalogue; # Put the retained ADT name in this scope for construction.
    entry_value: Catalogue->Item = ref Entry(Entry.Initial); # Use the retained alias and ADT initializer.
    remote_module := load Catalogue path; # Bind the compiled signatures on the selected path.
    if (remote_module == nil || entry_value.count != 7 || Catalogue->Label != "☀; }" ||
        Catalogue->Floor != big "-9223372036854775808" || remote_module->add(Catalogue->Step) != 84) {
        raise "compiled Catalogue interface mismatch"; # Diagnose a link or value mismatch.
    }
    if (held != nil) {
        remote_module = nil; # Release the typed import before retiring its generation.
        held.close(); # Close the live request fid independently from the copied bytes.
        (saved, nil) := natives->moduledeclaration(info); # The description outlives the request.
        if (saved != "Catalogue") {
            raise "description lost after closing live request";
        }
    }
    sys->print("PASS embedded declaration and typed Dis load\n");
}


# EN: Wait for a test peer to publish the live service after mounting.
# RU: Дождаться публикации живой службы после монтирования узла.
awaitlive(sys: Sys)
{
    began := sys->millisec(); # Bound delayed peer startup.
    while (sys->millisec()-began < 4000) {
        (live, nil) := sys->stat("/peer/.dis-load"); # Read the peer's service directory.
        if (live == 0) {
            return; # The live request now has its own lifetime and timeout.
        }
        sys->sleep(10); # Yield while the peer starts.
    }
    raise "peer did not publish its live Dis loader"; # Show startup separately from a link failure.
}
