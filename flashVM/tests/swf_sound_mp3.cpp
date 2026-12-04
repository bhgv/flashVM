/* Public SWF4-8 event MP3 extraction: effective geometry, latency, complete validation and PCM bounds. */
#include <stdio.h>
#include <stdlib.h>
#include "swf_sound_fixture.hpp"
#include "swf_mp3_fixture.hpp"
#include <cstdlib>

using namespace sound_fixture;


/* Deliberately wrong advisory flags must not alter MPEG rate/channel decoding. */
static Bytes
mp3_movie(const mp3_fixture::Fixture &fixture, int seek, unsigned version = 8, unsigned long declared = 0)
{
    Bytes payload, tags;
    word(payload, seek);
    for (size_t i = 0; i < fixture.size; ++i)
    {
        payload.push_back(fixture.data[i]);
    }
    if (!declared)
    {
        declared = (unsigned long)((long)fixture.frames - seek);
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
        for (size_t f = 0; f < sizeof(mp3_fixture::fixtures) / sizeof(mp3_fixture::fixtures[0]); ++f)
        {
            const mp3_fixture::Fixture &fixture = mp3_fixture::fixtures[f];
            const int offsets[] = {0, 529, -529, -32768};
            for (size_t variant = 0; variant < sizeof(offsets) / sizeof(offsets[0]); ++variant)
            {
                const int seek = offsets[variant];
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
                      info.bits_per_sample == 16 && info.sample_count == (unsigned long)((long)fixture.frames - seek)))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                short pcm[4] = {123, 456, 789, 321};
                size_t written = 91;
                for (size_t p = 0; p < sizeof(mp3_fixture::positions) / sizeof(mp3_fixture::positions[0]); ++p)
                {
                    const long position = (long)mp3_fixture::positions[p] - seek;
                    if (position < 0)
                    {
                        continue;
                    }
                    if (!(fvm_swf_sound_read_pcm(c, 7, (unsigned long)position, 1, pcm, 4, &written) ==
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
                if (seek < 0)
                {
                    if (fvm_swf_sound_read_pcm(c, 7, (unsigned long)(-seek - 1), 2, pcm, 4, &written) != FVM_OK ||
                        written != fixture.channels * 2U)
                    {
                        fprintf(stderr, "%s:%d: cannot read the padding boundary\n", __FILE__, __LINE__);
                        exit(EXIT_FAILURE);
                    }
                    for (unsigned ch = 0; ch < fixture.channels; ++ch)
                    {
                        if (pcm[ch] || std::labs(pcm[fixture.channels + ch] - (long)fixture.golden[ch]) > 2)
                        {
                            fprintf(stderr, "%s:%d: incorrect signed padding boundary\n", __FILE__, __LINE__);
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
            Bytes swf = mp3_movie(fixture, 0, version, (unsigned long)fixture.frames + 1);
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
            swf = mp3_movie(fixture, -1, version, 1);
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
    Bytes seek_only, empty_mp3_tags;
    word(seek_only, 0xffff);
    tag(empty_mp3_tags, 14, sound(7, 0x22, 1, seek_only.begin(), seek_only.size()));
    const Bytes empty_mp3 = movie(empty_mp3_tags, 8);
    size_t written = 91;
    if (!(fvm_load_memory(c, empty_mp3.begin(), empty_mp3.size()) == FVM_OK &&
          fvm_swf_sound_read_pcm(c, 7, 0, 0, 0, 0, &written) == FVM_INVALID_ARGUMENT && !written))
    {
        fprintf(stderr, "%s:%d: a negative seek cannot replace absent MP3 packets\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    Bytes old = mp3_movie(mp3_fixture::fixtures[0], 0, 3);
    if (!(fvm_load_memory(c, old.begin(), old.size()) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    written = 91;
    if (!(fvm_swf_sound_read_pcm(c, 7, 0, 0, 0, 0, &written) == FVM_UNSUPPORTED && !written))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}
