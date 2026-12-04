/* Copyright (c) 2026 bhgv
 * EN: Negotiate and restore numbered V4L2 device modes on the SDL owner.
 * RU: Согласовать и восстановить режимы устройства V4L2 в потоке SDL.
 */


/* EN: Convert a driver frame interval to frames per second, or zero if it is absent.
 * RU: Перевести интервал драйвера в частоту кадров либо вернуть ноль при его отсутствии. */
static double frame_rate(const struct v4l2_fract *interval)
{
    return interval->numerator ? (double)interval->denominator / interval->numerator : 0;
}


/* EN: Measure the closest known cadence at one candidate YUYV size.
 * RU: Получить отклонение ближайшей известной частоты кадров для размера YUYV. */
static double rate_error(int fd, unsigned int width, unsigned int height, double wanted)
{
    struct v4l2_frmivalenum interval;
    double best = HUGE_VAL;
    memset(&interval, 0, sizeof(interval));
    interval.pixel_format = V4L2_PIX_FMT_YUYV;
    interval.width = width;
    interval.height = height;
    for (interval.index = 0; interval.index < FVM_V4L2_MODE_LIMIT; ++interval.index)
    {
        double error;
        if (camera_ioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &interval) < 0)
        {
            break;
        }
        if (interval.type == V4L2_FRMIVAL_TYPE_DISCRETE)
        {
            const double rate = frame_rate(&interval.discrete);
            if (rate <= 0)
            {
                continue;
            }
            error = fabs(rate - wanted);
            best = error < best ? error : best;
        }
        else
        {
            const double lowest = frame_rate(&interval.stepwise.max);
            const double highest = frame_rate(&interval.stepwise.min);
            if (lowest > 0 && highest >= lowest)
            {
                best = wanted < lowest ? lowest - wanted : wanted > highest ? wanted - highest : 0;
            }
            break;
        }
    }
    return best;
}


/* EN: In frame-rate-first mode, prefer a supported discrete geometry with the
 * closest advertised cadence. Otherwise let S_FMT choose the requested area.
 * RU: При приоритете частоты выбрать размер с ближайшей объявленной частотой.
 * При приоритете размеров передать их драйверу через S_FMT. */
static void choose_extent(int fd, const FVM_AVM1CameraMode *mode, unsigned int *width, unsigned int *height)
{
    struct v4l2_frmsizeenum size;
    double timing = HUGE_VAL;
    double distance = HUGE_VAL;
    *width = mode->width > FVM_V4L2_CAPTURE_MAX_EXTENT ? FVM_V4L2_CAPTURE_MAX_EXTENT : mode->width;
    *height = mode->height > FVM_V4L2_CAPTURE_MAX_EXTENT ? FVM_V4L2_CAPTURE_MAX_EXTENT : mode->height;
    if (mode->favor_area)
    {
        return;
    }
    memset(&size, 0, sizeof(size));
    size.pixel_format = V4L2_PIX_FMT_YUYV;
    for (size.index = 0; size.index < FVM_V4L2_MODE_LIMIT; ++size.index)
    {
        double candidate, difference;
        if (camera_ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &size) < 0 || size.type != V4L2_FRMSIZE_TYPE_DISCRETE)
        {
            break;
        }
        if (!size.discrete.width || !size.discrete.height || size.discrete.width > FVM_V4L2_CAPTURE_MAX_EXTENT ||
            size.discrete.height > FVM_V4L2_CAPTURE_MAX_EXTENT || size.discrete.width % 2U)
        {
            continue;
        }
        candidate = rate_error(fd, size.discrete.width, size.discrete.height, mode->fps);
        difference = fabs((double)size.discrete.width - mode->width) +
            fabs((double)size.discrete.height - mode->height);
        if (candidate < timing || (candidate != HUGE_VAL && candidate == timing && difference < distance))
        {
            timing = candidate;
            distance = difference;
            *width = size.discrete.width;
            *height = size.discrete.height;
        }
    }
}


/* EN: Request a supported frame period and read back the negotiated rate.
 * RU: Запросить поддерживаемый период и прочитать согласованную частоту кадров. */
static double configure_rate(int fd, double wanted)
{
    struct v4l2_streamparm parameters;
    struct v4l2_captureparm *capture = &parameters.parm.capture;
    double previous;
    memset(&parameters, 0, sizeof(parameters));
    parameters.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (camera_ioctl(fd, VIDIOC_G_PARM, &parameters) < 0)
    {
        return 0;
    }
    previous = frame_rate(&capture->timeperframe);
    if (wanted > 0 && wanted <= (UINT_MAX - 1.0) / FVM_V4L2_RATE_SCALE &&
        (capture->capability & V4L2_CAP_TIMEPERFRAME))
    {
        capture->timeperframe.numerator = FVM_V4L2_RATE_SCALE;
        capture->timeperframe.denominator = (unsigned int)(wanted * FVM_V4L2_RATE_SCALE + 0.5);
        if (camera_ioctl(fd, VIDIOC_S_PARM, &parameters) == 0)
        {
            return frame_rate(&capture->timeperframe);
        }
    }
    return previous;
}


/* EN: Set the mode and begin capture on an unconfigured queue.
 * RU: Настроить режим и начать захват в свободную очередь. */
static FVM_Result activate_mode(FVM_LinuxCamera *camera, const FVM_AVM1CameraMode *mode)
{
    unsigned int width, height;
    FVM_Result result;
    choose_extent(camera->fd, mode, &width, &height);
    result = configure_format(camera, width, height);
    if (result == FVM_OK)
    {
        camera->fps = configure_rate(camera->fd, mode->fps);
        result = start_stream(camera);
    }
    return result;
}


/* EN: Release the queue before changing formats, retaining the device descriptor.
 * RU: Освободить очередь для смены формата, сохранив дескриптор устройства. */
static int reset_queue(FVM_LinuxCamera *camera)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    struct v4l2_requestbuffers request;
    if (camera->streaming && camera_ioctl(camera->fd, VIDIOC_STREAMOFF, &type) < 0)
    {
        return 0;
    }
    camera->streaming = 0;
    release_buffers(camera);
    memset(&request, 0, sizeof(request));
    request.type = type;
    request.memory = V4L2_MEMORY_MMAP;
    return camera_ioctl(camera->fd, VIDIOC_REQBUFS, &request) == 0;
}


/* EN: Consume one validated script request on the current descriptor. Recover
 * the previous mode after a negotiation failure, or report a lost source.
 * RU: Применить проверенный запрос к открытому устройству. При отказе
 * восстановить прежний режим либо сообщить о потере источника. */
static FVM_Result change_mode(FVM_LinuxCamera *camera, const FVM_AVM1CameraMode *wanted)
{
    FVM_AVM1CameraMode old;
    const FVM_AVM1CameraMode *last = &camera->last_request;
    FVM_Result result;
    if (last->width == wanted->width && last->height == wanted->height &&
        last->fps == wanted->fps && last->favor_area == wanted->favor_area)
    {
        return FVM_OK;
    }
    old.struct_size = sizeof(old);
    old.width = camera->frame.width;
    old.height = camera->frame.height;
    old.fps = camera->fps;
    old.favor_area = 1;
    if (!reset_queue(camera))
    {
        return FVM_NOT_FOUND;
    }
    result = activate_mode(camera, wanted);
    if (result != FVM_OK)
    {
        return reset_queue(camera) && activate_mode(camera, &old) == FVM_OK ? FVM_OK : FVM_NOT_FOUND;
    }
    camera->last_request = *wanted;
    return FVM_OK;
}
