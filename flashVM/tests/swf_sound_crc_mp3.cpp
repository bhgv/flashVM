/* Public SWF4-8 free-format MP3 extraction: effective geometry, latency, complete validation and PCM bounds. */
#include <stdio.h>
#include <stdlib.h>
#include "swf_sound_fixture.hpp"
#include "flashvm/swf_sound.h"
#include "swf_crc_mp3_fixture.hpp"
#include <cstdlib>

using namespace sound_fixture;


/* Deliberately wrong advisory flags must not alter MPEG rate/channel decoding. */
static Bytes
mp3_movie(const crc_mp3_fixture::Fixture &fixture, unsigned seek, unsigned version = 8, unsigned long declared = 0)
{
    Bytes payload, tags;
    word(payload, seek);
    for (size_t i = 0; i < fixture.size; ++i)
    {
        payload.push_back(fixture.data[i]);
    }
    if (!declared)
    {
        declared = (unsigned long)(5760 - seek);
    }
    tag(tags, 14, sound(7, 0x22, declared, payload.begin(), payload.size()));
    return movie(tags, version);
}


int main()
{
    FVM_Config cfg;
    FVM_Runtime *rt = 0;
    FVM_Context *c = 0;
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &rt) == FVM_OK &&
          fvm_context_create(rt, &c) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    for (unsigned version = 4; version <= 8; ++version)
    {
        for (size_t f = 0; f < sizeof(crc_mp3_fixture::fixtures) / sizeof(crc_mp3_fixture::fixtures[0]); ++f)
        {
            const crc_mp3_fixture::Fixture &fixture = crc_mp3_fixture::fixtures[f];
            for (unsigned seek = 0; seek <= 529; seek += 529)
            {
                Bytes swf = mp3_movie(fixture, seek, version);
                if (!(fvm_load_memory(c, swf.begin(), swf.size()) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                FVM_SWFSoundInfo info;
                info.struct_size = sizeof(info);
                if (!(fvm_swf_sound_info(c, 7, &info) == FVM_OK && info.format == FVM_SWF_SOUND_MP3 &&
                      info.sample_rate == fixture.rate && info.channels == fixture.channels &&
                      info.bits_per_sample == 16 && info.sample_count == 5760 - seek))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                short pcm[4] = {123, 456, 789, 321};
                size_t written = 91;
                for (size_t p = 0; p < sizeof(crc_mp3_fixture::positions) / sizeof(crc_mp3_fixture::positions[0]); ++p)
                {
                    size_t position = crc_mp3_fixture::positions[p];
                    if (position < seek)
                    {
                        continue;
                    }
                    if (!(fvm_swf_sound_read_pcm(c, 7, (unsigned long)(position - seek), 1, pcm, 4, &written) ==
                              FVM_OK &&
                          written == fixture.channels))
                    {
                        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                        exit(EXIT_FAILURE);
                    }
                    for (unsigned ch = 0; ch < fixture.channels; ++ch)
                    {
                        if (!(std::labs((long)pcm[ch] - fixture.golden[p * fixture.channels + ch]) <= 2))
                        {
                            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                            exit(EXIT_FAILURE);
                        }
                    }
                }
                if (!(fvm_swf_sound_read_pcm(c, 7, info.sample_count, 0, 0, 0, &written) == FVM_OK && !written))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(fvm_swf_sound_read_pcm(c, 7, info.sample_count, 1, pcm, 4, &written) == FVM_INVALID_ARGUMENT &&
                      !written))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(fvm_swf_sound_read_pcm(c, 7, 0, 1, pcm, 0, &written) == FVM_INVALID_ARGUMENT && !written))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                /* A malformed final byte range must reject even an early or empty read. */
                Bytes bad = swf;
                bad[bad.size() - 5] = 255; /* Last MPEG byte can be arbitrary; use a short tag payload below. */
                Bytes payload, tags;
                word(payload, seek);
                for (size_t i = 0; i + 1 < fixture.size; ++i)
                {
                    payload.push_back(fixture.data[i]);
                }
                tag(tags, 14, sound(7, 0x22, info.sample_count, payload.begin(), payload.size()));
                bad = movie(tags, version);
                if (!(fvm_load_memory(c, bad.begin(), bad.size()) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                pcm[0] = 123;
                if (!(fvm_swf_sound_read_pcm(c, 7, 0, 1, pcm, 4, &written) == FVM_INVALID_ARGUMENT && !written &&
                      pcm[0] == 123))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(fvm_swf_sound_read_pcm(c, 7, 0, 0, 0, 0, &written) == FVM_INVALID_ARGUMENT && !written))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
            }
            /* A damaged terminal checksum must fail even an empty or early range read. */
            Bytes damaged;
            for (size_t i = 0; i < fixture.size; ++i)
            {
                damaged.push_back(fixture.data[i]);
            }
            size_t at = 0, last = 0;
            while (at < fixture.size)
            {
                last = at;
                at += (fixture.rate >= 32000 ? 144000UL : 72000UL) * fixture.kbps / fixture.rate +
                      ((fixture.data[at + 2] & 2) != 0);
            }
            damaged[last + 4] ^= 1;
            Bytes payload, tags;
            word(payload, 0);
            for (size_t i = 0; i < damaged.size(); ++i)
            {
                payload.push_back(damaged[i]);
            }
            tag(tags, 14, sound(7, 0x22, 5760, payload.begin(), payload.size()));
            Bytes bad = movie(tags, version);
            if (!(fvm_load_memory(c, bad.begin(), bad.size()) == FVM_OK))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            short pcm[2] = {91, 92};
            size_t count = 999;
            if (!(fvm_swf_sound_read_pcm(c, 7, 0, 1, pcm, 2, &count) == FVM_INVALID_ARGUMENT && !count &&
                  pcm[0] == 91 && pcm[1] == 92))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            if (!(fvm_swf_sound_read_pcm(c, 7, 0, 0, 0, 0, &count) == FVM_INVALID_ARGUMENT && !count))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            Bytes swf = mp3_movie(fixture, 0, version, (unsigned long)5760 + 1);
            if (!(fvm_load_memory(c, swf.begin(), swf.size()) == FVM_OK))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            size_t written = 91;
            if (!(fvm_swf_sound_read_pcm(c, 7, 0, 0, 0, 0, &written) == FVM_INVALID_ARGUMENT && !written))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            swf = mp3_movie(fixture, 65535, version, 1);
            if (!(fvm_load_memory(c, swf.begin(), swf.size()) == FVM_OK))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
            short silence[2] = {321, 654};
            if (!(fvm_swf_sound_read_pcm(c, 7, 0, 1, silence, 2, &written) == FVM_OK &&
                  written == fixture.channels && !silence[0] && (written == 1 || !silence[1])))
            {
                fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                exit(EXIT_FAILURE);
            }
        }
    }
    Bytes old = mp3_movie(crc_mp3_fixture::fixtures[0], 0, 3);
    if (!(fvm_load_memory(c, old.begin(), old.size()) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    size_t written = 91;
    if (!(fvm_swf_sound_read_pcm(c, 7, 0, 0, 0, 0, &written) == FVM_UNSUPPORTED && !written))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}
