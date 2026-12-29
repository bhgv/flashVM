/* Copyright (c) 2026 bhgv
 * EN: Check the encoder's publication and header boundary contract.
 * RU: Проверить правила публикации и границы заголовка кодировщика.
 */
#include "swl.h"
#include <stdio.h>
#include <string.h>

typedef struct
{
    unsigned calls;
    int refuse;
    unsigned version;
} WriterState;

static uint32_t length(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int write_movie(void *user, const unsigned char *data, size_t size)
{
    WriterState *state = (WriterState *)user;
    ++state->calls;
    return !state->refuse && size >= 22 && !memcmp(data, "ZWS", 3) && data[3] == state->version &&
        length(data + 4) == 16 && length(data + 8) == size - 17 &&
        length(data + 13) <= 1024U * 1024U;
}

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
    unsigned char fws[16] = {'F', 'W', 'S', 13, 16, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0, 0};
    unsigned char original[16];
    WriterState state = {0, 0, 13};
    char error[128];
    memcpy(original, fws, sizeof(fws));
    if (!swl_zws_available())
    {
        CHECK(!swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
        CHECK(state.calls == 0 && error[0] && !memcmp(fws, original, sizeof(fws)));
        return 0;
    }
    CHECK(swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
    CHECK(state.calls == 1 && !memcmp(fws, original, sizeof(fws)));
    for (unsigned version = 14; version <= 38; ++version)
    {
        fws[3] = (unsigned char)version;
        state.version = version;
        CHECK(swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
        CHECK(fws[3] == version);
    }
    state.calls = 0;
    state.version = 13;
    CHECK(!swl_encode_zws(NULL, sizeof(fws), write_movie, &state, error, sizeof(error)));
    CHECK(!swl_encode_zws(fws, sizeof(fws), NULL, &state, error, sizeof(error)));
    CHECK(!swl_encode_zws(fws, 8, write_movie, &state, error, sizeof(error)));
    CHECK(!swl_encode_zws(fws, sizeof(fws) - 1, write_movie, &state, error, sizeof(error)));
    CHECK(!swl_encode_zws(fws, SWL_ZWS_MAX_BYTES + 1U, write_movie, &state, error, sizeof(error)));
    fws[0] = 'C';
    CHECK(!swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
    fws[0] = 'F';
    fws[3] = 12;
    CHECK(!swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
    fws[3] = SWL_ABC_MAX_VERSION + 1U;
    CHECK(!swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
    CHECK(state.calls == 0 && error[0]);
    fws[3] = 13;
    state.refuse = 1;
    CHECK(!swl_encode_zws(fws, sizeof(fws), write_movie, &state, error, sizeof(error)));
    CHECK(state.calls == 1 && error[0] && !memcmp(fws, original, sizeof(fws)));
    return 0;
}
