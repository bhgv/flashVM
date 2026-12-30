/* Copyright (c) 2026 bhgv
 * EN: Fixed RGBA8 camera byte-stream contract over ordinary Styx files.
 * RU: Контракт потока кадров RGBA8 через обычные файлы Styx.
 */
#ifndef STYXRPC_CAMERA_CONTROL_H
#define STYXRPC_CAMERA_CONTROL_H

#define STYXRPC_CAMERA_MAX_EXTENT 1920U /* Pixel bound per axis. */
#define STYXRPC_CAMERA_PIXEL_BYTES 4U /* Straight R,G,B,A bytes, tight rows. */
#define STYXRPC_CAMERA_CTL_BYTES 128U /* Capacity including terminator. */
#define STYXRPC_CAMERA_CTL_FORMAT "enc rgba8\nwidth %u\nheight %u\n" /* Exact immutable ASCII metadata. */
#define STYXRPC_CAMERA_CTL_RETIRE_OFFSET 128U /* Separate one-byte retirement query. */
#define STYXRPC_CAMERA_CTL_RETIRING 0U /* Clunked deferred data still retained. */
#define STYXRPC_CAMERA_CTL_IDLE 1U /* No clunked deferred data retained. */

#endif
