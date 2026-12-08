# styxrpc_control_set_movie

[Русский](control_set_movie.ru.md) · [Control source snapshots](control_set_sources.md)

`void styxrpc_control_set_movie(StyxRpcControl *control, int (*snapshot)(void *, unsigned char **, size_t *), int (*command)(void *, const char *, size_t));`

Include `<styxrpc/control.h>` and link the StyxRpc Serve library. Call on the
server owner before serving files. `control` is the borrowed control tree.
A null snapshot callback removes the optional `.debug-movie` file. A null
command callback makes it read-only.
A null control has no effect.

On a fid's first read, the callback receives the original borrowed control
context and storage for a byte pointer and length. Return 1 with a complete
`malloc`-owned snapshot, or 0 to fail the read. The fid keeps one immutable
copy until clunk. Subsequent reads use ordinary byte offsets, including at a
debugger stop. Connections without this callback omit the file. The command callback borrows
the same context and one counted byte write. It returns 1 for an accepted
command or 0 to reject it. A writer can commit at most one command per fid.

In FlashVM's playback adapter, the file begins with eight unsigned decimal
fields separated by single spaces and terminated by LF. The fields give the
image generation, timeline stop (zero while running), last acknowledged
view command, raster revision, width, height, tree byte count and compressed
raster byte count. Exactly the indicated UTF-8 tree bytes and zlib-compressed
straight RGBA bytes follow. An absent raster has zero dimensions and byte
count. The longest side is at most 512 pixels.

The target accepts `scene <generation> <stop> 0 <id>` to select,
`scene <generation> <stop> 1 <id>` to focus, and
`scene <generation> <stop> 2 <x> <y>` to pick on a stopped preview.
Focus 0 restores Stage. Commands are ASCII writes on `.debug-movie` and do not
advance the movie. A mismatched generation or stop is rejected.
