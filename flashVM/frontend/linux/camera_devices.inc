/* Copyright (c) 2026 bhgv
 * EN: Probe numbered V4L2 capture devices without starting capture.
 * RU: Проверить номерные устройства захвата V4L2 без запуска съёмки.
 */

#define FVM_V4L2_DEVICE_PARENT "/dev" /* Directory with the supported video nodes. */


/* EN: Check the borrowed descriptor for the supported V4L2 capture interface.
 * RU: Проверить заимствованный дескриптор на поддержку интерфейса захвата V4L2. */
static int capture_device(int fd)
{
    struct stat status;
    struct v4l2_capability capability;
    unsigned int features;
    memset(&capability, 0, sizeof(capability));
    if (fstat(fd, &status) < 0 || !S_ISCHR(status.st_mode) ||
        camera_ioctl(fd, VIDIOC_QUERYCAP, &capability) < 0)
    {
        return 0;
    }
    features = (capability.capabilities & V4L2_CAP_DEVICE_CAPS) ? capability.device_caps : capability.capabilities;
    return (features & V4L2_CAP_VIDEO_CAPTURE) && (features & V4L2_CAP_STREAMING);
}


/* EN: Look for packed YUYV on a capture descriptor. Do not select any format.
 * RU: Проверить наличие упакованного YUYV без выбора формата захвата. */
static int offers_yuyv(int fd)
{
    struct v4l2_fmtdesc format;
    memset(&format, 0, sizeof(format));
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    for (format.index = 0; format.index < FVM_V4L2_MODE_LIMIT; ++format.index)
    {
        if (camera_ioctl(fd, VIDIOC_ENUM_FMT, &format) < 0)
        {
            break;
        }
        if (format.pixelformat == V4L2_PIX_FMT_YUYV)
        {
            return 1;
        }
    }
    return 0;
}


/* EN/RU: See camera.h. / См. camera.h. */
FVM_Result fvm_linux_camera_list(void)
{
    DIR *directory = opendir(FVM_V4L2_DEVICE_PARENT);
    struct dirent *entry;
    if (!directory)
    {
        return FVM_ERROR;
    }
    while ((entry = readdir(directory)) != 0)
    {
        char path[sizeof(FVM_V4L2_DEVICE_PREFIX) + FVM_V4L2_DEVICE_DIGITS];
        const size_t prefix = sizeof(FVM_V4L2_DEVICE_PARENT);
        const size_t length = strlen(entry->d_name);
        int fd;
        if (length >= sizeof(path) - prefix)
        {
            continue;
        }
        memcpy(path, FVM_V4L2_DEVICE_PARENT "/", prefix);
        memcpy(path + prefix, entry->d_name, length + 1);
        if (!fvm_linux_camera_path(path))
        {
            continue;
        }
        fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
        if (fd >= 0)
        {
            if (capture_device(fd) && offers_yuyv(fd))
            {
                puts(path);
            }
            close(fd);
        }
    }
    closedir(directory);
    return FVM_OK;
}
