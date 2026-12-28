/* Copyright (c) 2026 bhgv
 * EN: Admit exact launcher-provided numeric addresses, tag selection and key file.
 * RU: Принять числовые адреса, выбор тегов и файл ключа от лаунчера.
 */
#define _POSIX_C_SOURCE 200809L
#include "paired_lanes_config.h"
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <openssl/crypto.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int used_key; /* One fresh inherited key can start exactly one port. / Ключ одноразовый. */


/* EN: Read a positive decimal uint32 prefix and return the first following character.
 * RU: Прочитать положительный uint32 и вернуть первый следующий символ. */
static const char *number(const char *text, uint32_t *result)
{
    uint32_t value = 0;
    for (; *text >= '0' && *text <= '9'; ++text)
    {
        unsigned digit = (unsigned)(*text - '0');
        if (value > (UINT32_MAX - digit) / 10U)
        {
            return NULL;
        }
        value = value * 10U + digit;
    }
    *result = value;
    return value ? text : NULL;
}


/* EN: Check a numeric address, leaving DNS resolution out of the launch.
 * RU: Проверить числовой адрес без обращения к DNS. */
static int address(const char *text)
{
    struct in_addr ip4;
    struct in6_addr ip6;
    return text && (inet_pton(AF_INET, text, &ip4) == 1 || inet_pton(AF_INET6, text, &ip6) == 1);
}


/* EN: Copy the selected tag list with tag one reserved for values sharing ordering.
 * RU: Скопировать выбранные теги, сохранив тег 1 для значений с общим порядком. */
static int tags(DvmPairedLanesConfig *config, const char *text)
{
    if (!text)
    {
        text = "65536";
    }
    size_t count = 2;
    for (const char *at = text; *at; ++at)
    {
        if (*at == ',')
        {
            ++count;
        }
    }
    if (count > SIZE_MAX / sizeof(*config->tags))
    {
        return 0;
    }
    config->tags = malloc(count * sizeof(*config->tags));
    if (!config->tags)
    {
        return 0;
    }
    config->tags[config->count++] = DVM_LANES_DEFAULT_TAG;
    while ((text = number(text, &config->tags[config->count])) != NULL)
    {
        uint32_t tag = config->tags[config->count++];
        if (tag == DVM_LANES_DEFAULT_TAG)
        {
            return 0;
        }
        if (!*text)
        {
            return 1;
        }
        if (*text++ != ',')
        {
            return 0;
        }
    }
    return 0;
}


/* EN: Consume an exact regular descriptor, reading at offset zero. Never read a blocking pipe.
 * RU: Забрать точный обычный дескриптор и читать с нулевого смещения, без ожидания pipe. */
static int key_file(int fd, unsigned char *key)
{
    struct stat status;
    if (fstat(fd, &status) || !S_ISREG(status.st_mode) || status.st_size != STYXRPC_BULK_TCP_KEY_BYTES)
    {
        return 0;
    }
    if (__atomic_exchange_n(&used_key, 1, __ATOMIC_ACQ_REL))
    {
        return 0;
    }
    size_t filled = 0;
    while (filled < STYXRPC_BULK_TCP_KEY_BYTES)
    {
        ssize_t got = pread(fd, key + filled, STYXRPC_BULK_TCP_KEY_BYTES - filled, (off_t)filled);
        if (got < 0 && errno == EINTR)
        {
            continue;
        }
        if (got <= 0)
        {
            break;
        }
        filled += (size_t)got;
    }
    close(fd);
    return filled == STYXRPC_BULK_TCP_KEY_BYTES;
}


/* EN/RU: See paired_lanes_config.h. / См. paired_lanes_config.h. */
int dvm_paired_lanes_config(DvmPairedLanesConfig *config)
{
    config->local = getenv("DVM_UNIBUS_LANES_LOCAL");
    config->peer = getenv("DVM_UNIBUS_LANES_PEER");
    const char *fd_text = getenv("DVM_UNIBUS_LANES_KEY_FD");
    const char *max_text = getenv("DVM_UNIBUS_LANES_MAX");
    const char *mode = getenv("DVM_UNIBUS_LANES_MODE");
    uint32_t fd;
    const char *end = fd_text ? number(fd_text, &fd) : NULL;
    if (!end || *end || fd < 3 || fd > INT_MAX || !address(config->local) || !address(config->peer))
    {
        return 0;
    }
    if (mode && strcmp(mode, "adaptive") && strcmp(mode, "base"))
    {
        return 0;
    }
    config->base_only = mode && !strcmp(mode, "base");
    end = number(max_text ? max_text : "2", &config->lanes);
    if (!end || *end || !tags(config, getenv("DVM_UNIBUS_LANES_TAGS")) ||
        !key_file((int)fd, config->key))
    {
        free(config->tags);
        config->tags = NULL;
        OPENSSL_cleanse(config->key, sizeof(config->key));
        return 0;
    }
    return 1;
}
