# Copyright (c) 2026 bhgv
# EN: Open an exact generation from the Styx live module loader.
# RU: Открытие точного поколения через живой загрузчик модулей Styx.
Styxmodule: module {
    PATH: con "styxmodule.dis"; # Installed library name.

    Held: adt {
        directory: string; # Exact generation path passed to an ordinary typed load.
        request: ref Sys->FD; # Request fid holding this generation.
        close: fn(held: self ref Held); # Release the request and retire this binding.
        description: fn(held: self ref Held): array of byte; # Copy its optional metadata.
    };

    init: fn(); # Bind Sys once before use.
    bind: fn(mount, image: string): ref Held; # Hold a .dis image by path relative to mount.
    readinfo: fn(directory: string): array of byte; # Read a published directory's .module-info.
};
