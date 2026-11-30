/* Copyright (c) 2026 bhgv
 * EN: Serve sequential local Styx sessions on a private Unix socket.
 * RU: Последовательные локальные сессии Styx через закрытый сокет Unix.
 */
static volatile sig_atomic_t daemon_stop; /* Set by SIGINT/SIGTERM on any thread. */


/* EN: Request shutdown without touching the VM or socket from a signal handler.
 * RU: Запросить завершение без доступа к VM или сокету из обработчика сигнала. */
static void stop_daemon(int signal_number)
{
    (void)signal_number;
    daemon_stop = 1;
}


/* EN: Verify the absolute socket path has a private parent owned by this user.
 * RU: Проверить, что абсолютный путь находится в закрытом каталоге пользователя. */
static int daemon_address(const char *path, struct sockaddr_un *address)
{
    struct stat directory;
    char parent[sizeof(address->sun_path)];
    char *last;
    size_t length = strlen(path);
    if (!length || path[0] != '/' || length >= sizeof(address->sun_path) || path[length - 1] == '/')
    {
        return 0;
    }
    memcpy(parent, path, length + 1);
    last = strrchr(parent, '/');
    if (last == parent)
    {
        return 0;
    }
    *last = '\0';
    if (stat(parent, &directory) || !S_ISDIR(directory.st_mode) ||
        directory.st_uid != geteuid() || (directory.st_mode & 077))
    {
        return 0;
    }
    memset(address, 0, sizeof(*address));
    address->sun_family = AF_UNIX;
    memcpy(address->sun_path, path, length + 1);
    return 1;
}


/* EN: Bind without replacing a pre-existing endpoint. Return an owned listener.
 * RU: Открыть слушателя, сохраняя существующий адрес при конфликте. */
static int daemon_listener(const char *path, struct stat *identity)
{
    struct sockaddr_un address;
    mode_t mask;
    int fd, bound;
    if (!daemon_address(path, &address))
    {
        errno = EINVAL;
        return -1;
    }
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
    {
        return -1;
    }
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0)
    {
        close(fd);
        return -1;
    }
    mask = umask(077);
    bound = bind(fd, (const struct sockaddr *)&address, sizeof(address));
    umask(mask);
    if (bound || lstat(path, identity))
    {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}


/* EN: Run a fresh playback context and window for each connected client.
 * RU: Запускать отдельный контекст и окно для каждого подключения. */
static int run_daemon(const char *path, FVM_ExecutionMode mode, int windowed, const char *capture)
{
    struct sigaction action;
    struct stat identity, current;
    struct pollfd incoming;
    int status = 0;
    int listener;
    memset(&action, 0, sizeof(action));
    action.sa_handler = stop_daemon;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) || sigaction(SIGTERM, &action, NULL))
    {
        return 1;
    }
    listener = daemon_listener(path, &identity);
    if (listener < 0)
    {
        perror("flashvm_styx_player: Unix listener");
        return 1;
    }
    if (listen(listener, 4) || printf("styx listening %s\n", path) < 0 || fflush(stdout))
    {
        status = 1;
    }
    incoming.fd = listener;
    incoming.events = POLLIN;
    while (!status && !daemon_stop)
    {
        int ready = poll(&incoming, 1, 250);
        if (ready < 0 && errno == EINTR)
        {
            continue;
        }
        if (ready < 0 || (ready && !(incoming.revents & POLLIN)))
        {
            status = 1;
        }
        else if (ready && !daemon_stop)
        {
            int fd = accept(listener, NULL, NULL);
            if (fd < 0)
            {
                if (errno != EINTR)
                {
                    status = 1;
                }
            }
            else if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0)
            {
                close(fd);
            }
            else
            {
                FVM_PairedView *view = fvm_paired_view_create(windowed, capture);
                if (view)
                {
                    if (run(fd, mode, view, PLAYER_SERVE_FORWARD, 0, NULL, &daemon_stop))
                    {
                        fputs("flashvm_styx_player: local Styx session failed\n", stderr);
                    }
                    fvm_paired_view_destroy(view);
                }
                else
                {
                    close(fd);
                    status = 1;
                }
            }
        }
    }
    close(listener);
    if (!lstat(path, &current) && current.st_ino == identity.st_ino && current.st_dev == identity.st_dev)
    {
        unlink(path);
    }
    return status;
}
