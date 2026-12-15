/* Copyright (c) 2026 bhgv
 * EN: Isolated Styx asset provider for the native FlashVM playback fixture.
 * RU: Отдельный провайдер ресурсов Styx для нативной проверки плеера.
 */
#ifndef FVM_TEST_MOVIE_ASSETS_H
#define FVM_TEST_MOVIE_ASSETS_H
#include "styxrpc/serve.h"
#include "client.h"
#include <pthread.h>

typedef struct MovieAssets
{
    pthread_t thread;      /* Joins the fixture VFS server. */
    StyxRpcServer *server; /* Consumed by the thread. */
    StyxClient *client;    /* Borrowed by FlashVM until stop. */
    int running;          /* Thread started successfully. */
} MovieAssets;


/* EN: Start a dedicated Styx server exposing fixture files from share/.
 * RU: Запустить отдельный сервер Styx для файлов проверки из share/. */
int test_movie_assets_start(MovieAssets *provider);


/* EN: Start a dedicated Styx pair in provider with a client offer of msize
 * bytes. Borrow tree and state until stop. Return 1 when attached, 0 on failure.
 * RU: Запустить отдельную пару Styx в provider с предложением клиента msize
 * байтов. Заимствовать tree и state до остановки. Вернуть 1 при подключении,
 * 0 при отказе. */
int test_movie_assets_mount(MovieAssets *provider, const StyxRpcTree *tree, void *state, unsigned msize);


/* EN: Set up a fixture mount with optional deferred transfers before serving.
 * RU: Настроить подключение с необязательными отложенными передачами до запуска сервера. */
int test_movie_assets_mount_deferred(MovieAssets *provider, const StyxRpcTree *tree, void *state,
    unsigned msize, StyxRpcDeferFile select, int serial);


/* EN: Copy a plain SWF from source/size into bytes/target and extend its long
 * Metadata tag with XML whitespace. Buffers must be distinct. Return 1 on
 * success or 0 if the fixture cannot be extended to target bytes.
 * RU: Скопировать несжатый SWF из source/size в bytes/target и дополнить
 * длинный тег Metadata пробелами XML. Буферы должны различаться.
 * Вернуть 1 при успехе или 0, если образ нельзя увеличить до target байтов. */
int test_movie_assets_pad_metadata(const unsigned char *source, size_t size, unsigned char *bytes, size_t target);


/* EN: Close the client and join the asset server after playback teardown.
 * RU: Закрыть клиента и дождаться сервера после остановки плеера. */
void test_movie_assets_stop(MovieAssets *provider);

#endif
