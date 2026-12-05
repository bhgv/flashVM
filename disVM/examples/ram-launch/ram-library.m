# Copyright (c) 2026 bhgv
# EN: Ordinary Dis imports for a library installed in the receiver's RAM VFS.
# RU: Обычные импорты Dis для библиотеки, установленной в VFS получателя в памяти.
RamLibrary: module
{
    PATH: con "/ram/sample.dis";       # Receiving VM's path within its RAM mount.
    init: fn();                        # Fixture detects accidental executable startup.
    answer: fn(offset: int): int;      # Read from the receiver's own namespace.
};
