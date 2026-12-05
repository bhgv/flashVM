# DisVM image upload protocol

[Русский](PROTOCOL.ru.md) · [API](API.md)

Open `programs/.upload.NAME.dis` for writing on a delegated DisVM session whose owner reserved the name. Use ordinary Styx walk, open, write and clunk.

| Write offset | Record |
| --- | --- |
| 0 | Unsigned big-endian image length in one four- or eight-byte write |
| Header width onward | Contiguous image bytes |

The original four-byte form works up to 4,294,967,295 bytes. The eight-byte form uses the same endpoint on upgraded receivers. The largest protocol offset must fit a signed 64-bit value. The receiver also checks that the image is representable in its address space and grows its buffer as bytes arrive.

Each slot allows one writer. An incomplete image remains unavailable for read and launch. Closing its writer discards it and frees the slot. The final accepted write installs an immutable image. The slot cannot be overwritten in that session. Reading and execution use the normal named VFS routes. The loader separately enforces its signed 32-bit image extent.

[Sender](../../native/client/dis_upload.c) · [Receiver](../../native/terminal/unibus_server_upload.inc)
