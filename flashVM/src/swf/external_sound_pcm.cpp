/* Copyright (c) 2026 bhgv
 * EN: Read file MP3 framing and reuse the SWF MPEG Layer III decoder.
 * RU: Разбор файлового MP3 через декодер MPEG Layer III для SWF.
 */
#include "external_sound_pcm.hpp"
#include "sound_mp3.hpp"
#include "../core/execution_work_scope.hpp"
#include <cstring>
#include <new>

namespace
{
const size_t max_file_bytes = 16UL * 1024UL * 1024UL; /* Bound input scanning, including metadata. */
const size_t id3_header_bytes = 10U;                /* Fixed ID3v2 header/footer length. */
const size_t id3_size_offset = 6U;                  /* First of the four compressed size bytes. */
const unsigned int id3_size_bits = 7U;              /* Significant bits of each synchsafe octet. */
const unsigned int id3_size_flag = 0x80U;           /* Reserved high bit in a synchsafe octet. */
const unsigned int id3_footer_flag = 0x10U;          /* ID3v2.4 optional footer. */
const unsigned int id3_footer_version = 4U;        /* First ID3 version supporting a footer. */
const size_t id3v1_bytes = 128U;                    /* Fixed legacy trailer, recognized at packet boundary. */


/* EN: Offset bytes past one optional leading ID3v2 record. Do not copy
 * metadata; reject a malformed size or footer before scanning audio.
 * RU: Пропустить необязательную начальную запись ID3v2 без копирования
 * метаданных. Отклонить неверный размер или подвал до разбора звука. */
FVM_Result audio_offset(const unsigned char *bytes, size_t size, size_t &offset, bool final = true)
{
    offset = 0;
    if (!final && size < 3)
    {
        return FVM_NOT_FOUND;
    }
    if (size < 3 || std::memcmp(bytes, "ID3", 3))
    {
        return FVM_OK;
    }
    if (size < id3_header_bytes)
    {
        return final ? FVM_INVALID_ARGUMENT : FVM_NOT_FOUND;
    }
    if (bytes[3] < 2 || bytes[3] > id3_footer_version || bytes[4] == 0xffU)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t body = 0;
    for (size_t i = id3_size_offset; i < id3_header_bytes; ++i)
    {
        if (bytes[i] & id3_size_flag)
        {
            return FVM_INVALID_ARGUMENT;
        }
        body = (body << id3_size_bits) | bytes[i];
    }
    if (body > size - id3_header_bytes)
    {
        return final ? FVM_INVALID_ARGUMENT : FVM_NOT_FOUND;
    }
    offset = id3_header_bytes + body;
    if (bytes[3] == id3_footer_version && (bytes[5] & id3_footer_flag))
    {
        if (size - offset < id3_header_bytes)
        {
            return final ? FVM_INVALID_ARGUMENT : FVM_NOT_FOUND;
        }
        if (std::memcmp(bytes + offset, "3DI", 3) ||
            std::memcmp(bytes + offset + 3, bytes + 3, id3_header_bytes - 3))
        {
            return FVM_INVALID_ARGUMENT;
        }
        offset += id3_header_bytes;
    }
    return FVM_OK;
}


/* EN: Grow a retained vector inside its caller-supplied element limit, keeping the exact
 * reserve charge. The element count changes only after reserve succeeds.
 * RU: Расширить вектор в пределах допустимого числа элементов с точным учётом ёмкости.
 * Число элементов меняется только после успешного резервирования. */
template <class T>
FVM_Result resize(fvm_detail::vector<T> &values, size_t &capacity, size_t count, size_t limit)
{
    if (count > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (count > capacity)
    {
        size_t next = capacity < limit / 2 ? capacity * 2 : limit;
        if (next < count)
        {
            next = count;
        }
        try
        {
            values.reserve(next);
            capacity = next;
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    values.resize(count);
    return FVM_OK;
}


/* EN: Decode one pass at a fixed source geometry. Count or fill no more
 * than limit channel values. pcm is borrowed output, or null for a probe.
 * RU: Декодировать один проход с постоянным форматом источника. Считать
 * или записать до limit значений каналов. pcm заимствован или равен null. */
FVM_Result decode_pass(FVM_ExecutionWorkScope &work, const unsigned char *bytes, size_t end,
    size_t offset, size_t limit, short *pcm, size_t &values, FVM_SWFMP3Frame &source)
{
    FVM_SWFMP3Decoder decoder;
    values = 0;
    while (offset < end)
    {
        if (end - offset == id3v1_bytes && !std::memcmp(bytes + offset, "TAG", 3))
        {
            break;
        }
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_SWFMP3Frame packet;
        result = decoder.decode(bytes + offset, end - offset, &packet);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!values)
        {
            source = packet;
        }
        if (packet.rate != source.rate || packet.channels != source.channels)
        {
            return FVM_UNSUPPORTED;
        }
        const size_t count = packet.samples * packet.channels;
        if (count > limit - values)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (pcm)
        {
            std::memcpy(pcm + values, decoder.pcm, count * sizeof(*pcm));
        }
        values += count;
        offset += packet.bytes;
    }
    return values ? FVM_OK : FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See external_sound_pcm.hpp. / См. external_sound_pcm.hpp. */
FVM_Result fvm_external_sound_decode(FVM_Context *context, const void *input, size_t size, size_t limit,
    FVM_ExternalSoundPCM &out)
{
    if (!context || !input || !size || size > max_file_bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *bytes = static_cast<const unsigned char *>(input);
    size_t offset;
    FVM_Result result = audio_offset(bytes, size, offset);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_SWFMP3Frame source;
    size_t values;
    result = decode_pass(work, bytes, size, offset, limit / sizeof(short), 0, values, source);
    if (result != FVM_OK)
    {
        return result;
    }
    try
    {
        fvm_detail::vector<short> pcm(values);
        result = decode_pass(work, bytes, size, offset, pcm.size(), pcm.begin(), values, source);
        if (result != FVM_OK)
        {
            return result;
        }
        out.samples.swap(pcm);
        out.rate = source.rate;
        out.channels = source.channels;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See external_sound_pcm.hpp. / См. external_sound_pcm.hpp. */
FVM_ExternalSoundStream::FVM_ExternalSoundStream()
    : encoded_capacity_(0), sample_capacity_(0), offset_(0), header_(false)
{
}


/* EN/RU: See external_sound_pcm.hpp. / См. external_sound_pcm.hpp. */
size_t FVM_ExternalSoundStream::retained() const
{
    return encoded_capacity_ + pcm_bytes();
}


/* EN/RU: See external_sound_pcm.hpp. / См. external_sound_pcm.hpp. */
size_t FVM_ExternalSoundStream::pcm_bytes() const
{
    return sample_capacity_ * sizeof(short);
}


/* EN/RU: See external_sound_pcm.hpp. / См. external_sound_pcm.hpp. */
FVM_Result FVM_ExternalSoundStream::append(FVM_Context *context, const void *input, size_t size, bool final,
    size_t limit, FVM_ExternalSoundPCM &pcm)
{
    if (!input || !size || size > max_file_bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *bytes = static_cast<const unsigned char *>(input);
    if (final)
    {
        if (size < encoded_.size() ||
            (encoded_.size() && std::memcmp(bytes, encoded_.begin(), encoded_.size())))
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<unsigned char>().swap(encoded_);
        encoded_capacity_ = 0;
    }
    else
    {
        const size_t base = encoded_.size();
        if (size > max_file_bytes - base || limit < pcm_bytes())
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t reserve_limit = limit - pcm_bytes();
        const FVM_Result result = resize(encoded_, encoded_capacity_, base + size,
            reserve_limit < max_file_bytes ? reserve_limit : max_file_bytes);
        if (result != FVM_OK)
        {
            return result;
        }
        std::memcpy(encoded_.begin() + base, input, size);
        bytes = encoded_.begin();
        size = encoded_.size();
    }
    if (!header_)
    {
        size_t start;
        const FVM_Result result = audio_offset(bytes, size, start, final);
        if (result != FVM_OK)
        {
            return !final && result == FVM_NOT_FOUND ? FVM_OK : result;
        }
        offset_ = start;
        header_ = true;
    }
    if (limit < encoded_capacity_)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t value_limit = (limit - encoded_capacity_) / sizeof(short);
    FVM_ExecutionWorkScope work(context);
    while (offset_ < size)
    {
        const unsigned char *packet_bytes = bytes + offset_;
        const size_t available = size - offset_;
        if (available >= 3 && available <= id3v1_bytes && !std::memcmp(packet_bytes, "TAG", 3))
        {
            if (final && available != id3v1_bytes)
            {
                return FVM_INVALID_ARGUMENT;
            }
            break;
        }
        size_t span;
        FVM_Result result = decoder_.span(packet_bytes, available, final, span);
        if (!final && result == FVM_NOT_FOUND)
        {
            break;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_SWFMP3Frame packet;
        result = decoder_.decode(packet_bytes, available, &packet);
        if (result != FVM_OK || packet.bytes != span)
        {
            return result != FVM_OK ? result : FVM_INVALID_ARGUMENT;
        }
        if (pcm.channels && (pcm.rate != packet.rate || pcm.channels != packet.channels))
        {
            return FVM_UNSUPPORTED;
        }
        const size_t old_values = pcm.samples.size();
        const size_t values = packet.samples * packet.channels;
        result = resize(pcm.samples, sample_capacity_, old_values + values, value_limit);
        if (result != FVM_OK)
        {
            return result;
        }
        std::memcpy(pcm.samples.begin() + old_values, decoder_.pcm, values * sizeof(short));
        pcm.rate = packet.rate;
        pcm.channels = packet.channels;
        offset_ += packet.bytes;
    }
    return final && pcm.samples.empty() ? FVM_INVALID_ARGUMENT : FVM_OK;
}
