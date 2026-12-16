/* Copyright (c) 2026 bhgv
 * EN: Shared fixture definitions for mounted AVM2 Loader tests.
 * RU: Общие определения проверок AVM2 Loader через смонтированный Styx.
 */
#ifndef FLASHVM_TEST_AVM2_MOVIES_H
#define FLASHVM_TEST_AVM2_MOVIES_H /* Fixture types and delay helpers. */
#include "movie-assets.h"
#include "flashvm/execution_mode.h"


/* EN: Measure one held server reply and the cancellation that retires it.
 * RU: Контролировать задержанный ответ сервера и отмену, которая его завершает. */
typedef struct HeldMovieRead
{
    int entered;    /* Published by provider when its callback waits. */
    int leave;      /* Owner lets the callback leave on teardown. */
    int cancelled;  /* Callback observed exact native request cancellation. */
    int finished;   /* Provider returned or reached its safety deadline. */
    int closed;     /* Server released the exact opened fid. */
} HeldMovieRead;


#define MOVIE_FIXTURE_LIMIT 32768U              /* Capacity for each checked-in movie. */
#define LOADER_TICKS 3000U                        /* Allows the short-reply profile to finish all files. */
#define LOADER_MSIZE_256 256U                    /* Whole-message size for the 256-byte profile. */
#define LOADER_MSIZE_500 500U                    /* Whole-message size for the short-reply profile. */
#define LOADER_MSIZE_128_KIB (128U * 1024U)       /* Whole-message size for the 128 KiB profile. */
#define LOADER_MSIZE_8_MIB (8U * 1024U * 1024U) /* Whole-message size for the 8 MiB profile. */
#define LOADER_MSIZE_16_MIB (16U * 1024U * 1024U) /* Whole-message size for the 16 MiB profile. */
#define LOADER_MSIZE_32_MIB (32U * 1024U * 1024U) /* Client offer for the 16 MiB profile. */
#define LOADER_SMALL_CHILD_SIZE 2048U           /* Encoded child size for the 256-byte profile. */
#define LOADER_MEDIUM_CHILD_SIZE 142000U        /* Encoded child size for the 500-byte and 128 KiB profiles. */
#define LOADER_IOUNIT_333 333U                   /* Server limit within the 128 KiB session. */
#define LOADER_SHORT_READ 57U                    /* Confirmed bytes in the deliberately short first reply. */
#define LOADER_STYX_HEADER_RESERVE 24U           /* Expected libstyx reserve within the whole message size. */

/* EN: View one fixture and optionally verify the request sizes on its server.
 * RU: Ссылка на тестовый фильм и необязательная проверка размеров запросов на сервере. */
typedef struct Image
{
    const unsigned char *bytes; /* Borrowed immutable SWF content. */
    size_t size;                /* Exact VFS extent, or zero for the mount root. */
    size_t unit;                /* Expected data limit for this fid, or zero for an unobserved file. */
    size_t first_read_limit;    /* Optional shorter reply to the first data request. */
    HeldMovieRead *held;        /* Optional gate for the first read in a separate delayed trial. */
    unsigned int eof_reads;     /* Server's probe count, observed after the server thread joins. */
} Image;

/* EN: Expected inputs and outcome for one mounted Loader scenario.
 * RU: Входные данные и ожидаемый результат одного сценария Loader по Styx. */
typedef struct LoaderProfile
{
    unsigned int msize;            /* Server's whole-message ceiling and expected negotiated size. */
    size_t child_size;             /* Exact encoded size of the first loaded child. */
    size_t first_read_limit;       /* Short first reply size, or zero for an ordinary read. */
    unsigned int nested_completed; /* Number of nested loads expected to finish before replacement. */
    unsigned int client_offer;     /* Client's whole-message proposal, or zero to use msize. */
    unsigned int server_iounit;    /* Optional smaller open reply data limit in bytes. */
} LoaderProfile;

#ifdef FVM_TEST_LOADER_OPEN_UNIT
/* EN: Set the server's test Ropen limit in bytes, or zero to use the normal reply.
 * RU: Задать проверяемый предел Ropen в байтах или ноль для штатного ответа. */
void test_avm2_loader_iounit(unsigned int unit);
#endif


enum MovieNode
{
    MountRoot,   /* Root directory. */
    DomainOne,   /* First AVM1-to-AVM2 fixture. */
    DomainTwo,   /* Alternate ABC layout. */
    Invalid,     /* Truncated data shared by both tests. */
    Subfolder,   /* Relative load directory for AS3. */
    Nested,      /* Initial child of the AS3 Loader. */
    Leaf,        /* Second instance of the same child in a new domain. */
    Replacement  /* Successful recovery from invalid.swf. */
};


/* EN: Pause a test poll to let the independent transport threads advance.
 * RU: Приостановить опрос теста для продвижения отдельных потоков транспорта. */
void test_avm2_loader_pause(void);


/* EN: Hold a deferred provider callback until cancelled or explicitly released.
 * RU: Удерживать отложенный колбэк поставщика до отмены или явного освобождения. */
void test_avm2_loader_hold(HeldMovieRead *read);


/* EN: Record retirement of the opened Image held by a provider callback.
 * RU: Отметить закрытие образа Image, удерживаемого колбэком поставщика. */
void test_avm2_loader_closed(void *cookie);


/* EN: Verify that playback and input can advance while read is held, and
 * replace the root while the active file owns a pending read.
 * RU: Проверить продвижение воспроизведения и ввода при задержанном read,
 * затем заменить корень с ожидающим запросом у открытого файла. */
int test_avm2_loader_cancel_read(FVM_Runtime *runtime, StyxClient *session,
    const Image *main, const Image *replacement, HeldMovieRead *read, FVM_ExecutionMode mode);

#endif
