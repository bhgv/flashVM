/* Copyright (c) 2026 bhgv
 * EN: Read explicitly authorized V4L2 images without blocking the SDL event loop.
 * RU: Читать кадры разрешённого устройства V4L2 без ожидания в цикле SDL.
 */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L /* Declare fixed device open flags and the V4L2 timestamp type. */
#endif
#include "camera.h"
#include <SDL.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <linux/videodev2.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define FVM_V4L2_DEVICE_PREFIX "/dev/video"            /* Linux numbered video-capture character node. */
#define FVM_V4L2_DEVICE_DIGITS 10U                     /* Length bound for the decimal node number. */
#define FVM_V4L2_CAPTURE_WIDTH 640U                    /* Requested initial width in pixels. */
#define FVM_V4L2_CAPTURE_HEIGHT 480U                   /* Requested initial height in pixels. */
#define FVM_V4L2_CAPTURE_MAX_EXTENT 1920U              /* Limit driver-negotiated dimensions and conversion cost. */
#define FVM_V4L2_CAPTURE_BUFFERS 4U                    /* Upper bound on mapped capture queue slots. */
#define FVM_V4L2_CAPTURE_MAX_BYTES (16U * 1024U * 1024U) /* Bound each reported mapping and input row span. */
#define FVM_V4L2_YUYV_BYTES_PER_PIXEL 2U                /* One packed YUYV pair occupies four bytes. */
#define FVM_V4L2_MODE_LIMIT 256U                        /* Bound each driver format or mode enumeration. */
#define FVM_V4L2_RATE_SCALE 1000U                       /* Frame-rate precision used for a V4L2 fraction. */

typedef struct FVM_LinuxCameraBuffer
{
    void *bytes;   /* Mapped driver queue slot, or MAP_FAILED if unused. */
    size_t size;   /* Full length returned by QUERYBUF. */
} FVM_LinuxCameraBuffer;

struct FVM_LinuxCamera
{
    int fd;                                               /* Nonblocking, close-on-exec V4L2 descriptor. */
    int streaming;                                        /* STREAMON succeeded and requires STREAMOFF. */
    unsigned int queued;                                  /* Number of acquired queue slots. */
    FVM_LinuxCameraBuffer buffers[FVM_V4L2_CAPTURE_BUFFERS]; /* Owned MMAP capture buffers. */
    unsigned int input_stride;                            /* Driver YUYV row distance in bytes. */
    size_t input_size;                                    /* Minimum complete negotiated input frame. */
    SDL_YUV_CONVERSION_MODE conversion;                   /* Matrix/range supplied to SDL for this frame. */
    FVM_MediaFrame frame;                                  /* Reusable RGBA output view and geometry. */
    unsigned char *pixels;                                /* Owned writable storage for frame.data. */
    double fps;                                           /* Last negotiated rate, zero if the driver omitted it. */
    FVM_AVM1CameraMode last_request;                        /* Avoid repeated restarts for the same script request. */
};


/* EN/RU: See camera.h. / См. camera.h. */
int fvm_linux_camera_path(const char *device)
{
    const size_t prefix = sizeof(FVM_V4L2_DEVICE_PREFIX) - 1;
    unsigned int count = 0;
    if (!device || strncmp(device, FVM_V4L2_DEVICE_PREFIX, prefix))
    {
        return 0;
    }
    device += prefix;
    while (*device >= '0' && *device <= '9' && count < FVM_V4L2_DEVICE_DIGITS)
    {
        ++device;
        ++count;
    }
    return count && !*device;
}


/* Retry interruptible driver calls, keeping O_NONBLOCK and the original errno on failure. */
static int camera_ioctl(int fd, unsigned long request, void *argument)
{
    int result;
    do
    {
        result = ioctl(fd, request, argument);
    } while (result < 0 && errno == EINTR);
    return result;
}


/* EN: Release mapped queue slots and the owned conversion buffer.
 * RU: Снять отображения буферов очереди и освободить буфер преобразования. */
static void release_buffers(FVM_LinuxCamera *camera)
{
    unsigned int i;
    for (i = 0; i < camera->queued; ++i)
    {
        if (camera->buffers[i].bytes != MAP_FAILED)
        {
            munmap(camera->buffers[i].bytes, camera->buffers[i].size);
        }
    }
    free(camera->pixels);
    camera->queued = 0;
    camera->pixels = 0;
    camera->frame.data = 0;
}


/* EN/RU: See camera.h. / См. camera.h. */
void fvm_linux_camera_close(FVM_LinuxCamera *camera)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (!camera)
    {
        return;
    }
    if (camera->streaming)
    {
        camera_ioctl(camera->fd, VIDIOC_STREAMOFF, &type);
    }
    release_buffers(camera);
    close(camera->fd);
    free(camera);
}


/* Negotiate a bounded, single-plane YUYV image, then allocate its tightly packed RGBA copy. */
static FVM_Result configure_format(FVM_LinuxCamera *camera, unsigned int width, unsigned int height)
{
    struct v4l2_format format;
    struct v4l2_pix_format *pixels = &format.fmt.pix;
    FVM_MediaFrame *frame = &camera->frame;
    memset(&format, 0, sizeof(format));
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    pixels->width = width;
    pixels->height = height;
    pixels->pixelformat = V4L2_PIX_FMT_YUYV;
    pixels->field = V4L2_FIELD_NONE;
    pixels->priv = V4L2_PIX_FMT_PRIV_MAGIC;
    if (camera_ioctl(camera->fd, VIDIOC_S_FMT, &format) < 0 || pixels->pixelformat != V4L2_PIX_FMT_YUYV ||
        pixels->field != V4L2_FIELD_NONE || !pixels->width || (pixels->width % 2U) || !pixels->height ||
        pixels->width > FVM_V4L2_CAPTURE_MAX_EXTENT || pixels->height > FVM_V4L2_CAPTURE_MAX_EXTENT ||
        pixels->bytesperline < pixels->width * FVM_V4L2_YUYV_BYTES_PER_PIXEL ||
        pixels->bytesperline > FVM_V4L2_CAPTURE_MAX_BYTES / pixels->height)
    {
        return FVM_UNSUPPORTED;
    }
    camera->input_stride = pixels->bytesperline;
    camera->input_size = (size_t)pixels->bytesperline * pixels->height;
    camera->conversion = SDL_YUV_CONVERSION_BT601;
    if (pixels->quantization == V4L2_QUANTIZATION_FULL_RANGE ||
        (pixels->quantization == V4L2_QUANTIZATION_DEFAULT && pixels->colorspace == V4L2_COLORSPACE_JPEG))
    {
        camera->conversion = SDL_YUV_CONVERSION_JPEG;
    }
    else if (pixels->ycbcr_enc == V4L2_YCBCR_ENC_709 ||
             (pixels->ycbcr_enc == V4L2_YCBCR_ENC_DEFAULT && pixels->colorspace == V4L2_COLORSPACE_REC709))
    {
        camera->conversion = SDL_YUV_CONVERSION_BT709;
    }
    frame->kind = FVM_MEDIA_VIDEO;
    frame->width = pixels->width;
    frame->height = pixels->height;
    frame->stride = pixels->width * FVM_MEDIA_RGBA_BYTES_PER_PIXEL;
    frame->size = frame->stride * frame->height;
    camera->pixels = (unsigned char *)malloc(frame->size);
    frame->data = camera->pixels;
    return frame->data ? FVM_OK : FVM_OUT_OF_MEMORY;
}


/* Map and queue each driver-provided MMAP slot, then begin streaming. Cleanup handles partial setup. */
static FVM_Result start_stream(FVM_LinuxCamera *camera)
{
    struct v4l2_requestbuffers request;
    unsigned int i;
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    memset(&request, 0, sizeof(request));
    request.count = FVM_V4L2_CAPTURE_BUFFERS;
    request.type = type;
    request.memory = V4L2_MEMORY_MMAP;
    if (camera_ioctl(camera->fd, VIDIOC_REQBUFS, &request) < 0 || !request.count ||
        request.count > FVM_V4L2_CAPTURE_BUFFERS)
    {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < request.count; ++i)
    {
        struct v4l2_buffer slot;
        FVM_LinuxCameraBuffer *buffer = &camera->buffers[i];
        memset(&slot, 0, sizeof(slot));
        slot.type = type;
        slot.memory = V4L2_MEMORY_MMAP;
        slot.index = i;
        if (camera_ioctl(camera->fd, VIDIOC_QUERYBUF, &slot) < 0 || slot.length < camera->input_size ||
            slot.length > FVM_V4L2_CAPTURE_MAX_BYTES)
        {
            return FVM_UNSUPPORTED;
        }
        buffer->size = slot.length;
        buffer->bytes = mmap(0, buffer->size, PROT_READ | PROT_WRITE, MAP_SHARED, camera->fd, slot.m.offset);
        ++camera->queued;
        if (buffer->bytes == MAP_FAILED || camera_ioctl(camera->fd, VIDIOC_QBUF, &slot) < 0)
        {
            return FVM_ERROR;
        }
    }
    if (camera_ioctl(camera->fd, VIDIOC_STREAMON, &type) < 0)
    {
        return FVM_ERROR;
    }
    camera->streaming = 1;
    return FVM_OK;
}

#include "camera_capture_mode.inc"
#include "camera_devices.inc"


/* EN/RU: See camera.h. / См. camera.h. */
FVM_Result fvm_linux_camera_open(FVM_Context *context, const char *device, FVM_LinuxCamera **out)
{
    FVM_LinuxCamera *camera;
    FVM_Result result;
    const FVM_AVM1CameraMode initial = {sizeof(FVM_AVM1CameraMode),
        FVM_V4L2_CAPTURE_WIDTH, FVM_V4L2_CAPTURE_HEIGHT, 0, 1};
    *out = 0;
    if (!fvm_linux_camera_path(device))
    {
        return FVM_INVALID_ARGUMENT;
    }
    camera = (FVM_LinuxCamera *)calloc(1, sizeof(*camera));
    if (!camera)
    {
        return FVM_OUT_OF_MEMORY;
    }
    camera->fd = open(device, O_RDWR | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
    if (camera->fd < 0)
    {
        free(camera);
        return FVM_NOT_FOUND;
    }
    result = capture_device(camera->fd) ? activate_mode(camera, &initial) : FVM_UNSUPPORTED;
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_camera_source(context, device);
    }
    if (result == FVM_OK)
    {
        *out = camera;
    }
    else
    {
        fvm_linux_camera_close(camera);
    }
    return result;
}


/* EN/RU: See camera.h. / См. camera.h. */
FVM_Result fvm_linux_camera_poll(FVM_LinuxCamera *camera, FVM_Context *context)
{
    struct v4l2_buffer slot;
    FVM_LinuxCameraBuffer *buffer;
    SDL_YUV_CONVERSION_MODE previous;
    FVM_Result requested;
    FVM_AVM1CameraMode mode;
    int converted = 0; /* Positive after a valid conversion, negative on conversion failure. */
    if (!camera)
    {
        return FVM_OK;
    }
    mode.struct_size = sizeof(mode);
    requested = fvm_avm1_camera_take_mode(context, &mode);
    if (requested == FVM_OK)
    {
        requested = change_mode(camera, &mode);
    }
    else if (requested == FVM_NOT_FOUND)
    {
        requested = FVM_OK;
    }
    if (requested != FVM_OK)
    {
        return requested;
    }
    memset(&slot, 0, sizeof(slot));
    slot.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    slot.memory = V4L2_MEMORY_MMAP;
    if (camera_ioctl(camera->fd, VIDIOC_DQBUF, &slot) < 0)
    {
        return errno == EAGAIN ? FVM_OK : FVM_NOT_FOUND;
    }
    if (slot.index >= camera->queued)
    {
        return FVM_NOT_FOUND;
    }
    buffer = &camera->buffers[slot.index];
    if (!(slot.flags & V4L2_BUF_FLAG_ERROR) && slot.bytesused >= camera->input_size && slot.bytesused <= buffer->size)
    {
        previous = SDL_GetYUVConversionMode();
        SDL_SetYUVConversionMode(camera->conversion);
        converted = SDL_ConvertPixels((int)camera->frame.width, (int)camera->frame.height, SDL_PIXELFORMAT_YUY2,
            buffer->bytes, (int)camera->input_stride, SDL_PIXELFORMAT_RGBA32, camera->pixels,
            (int)camera->frame.stride) == 0 ? 1 : -1;
        SDL_SetYUVConversionMode(previous);
    }
    if (converted > 0)
    {
        camera->frame.has_timestamp = (slot.flags & V4L2_BUF_FLAG_TIMESTAMP_MASK) == V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC &&
            slot.timestamp.tv_sec >= 0 && slot.timestamp.tv_usec >= 0 &&
            slot.timestamp.tv_usec < FVM_DEVICE_MICROSECONDS_PER_SECOND;
        if (camera->frame.has_timestamp)
        {
            camera->frame.seconds = (double)slot.timestamp.tv_sec +
                slot.timestamp.tv_usec / FVM_DEVICE_MICROSECONDS_PER_SECOND;
        }
    }
    if (camera_ioctl(camera->fd, VIDIOC_QBUF, &slot) < 0)
    {
        return FVM_NOT_FOUND;
    }
    return converted > 0 ? fvm_avm1_camera_frame(context, &camera->frame) : converted < 0 ? FVM_ERROR : FVM_OK;
}
