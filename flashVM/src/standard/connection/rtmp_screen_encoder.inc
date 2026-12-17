/* Copyright (c) 2026 bhgv
 * EN: Encode ScreenVideo tile differences and pace outgoing camera frames.
 * RU: Кодировать изменения плиток ScreenVideo и регулировать темп передачи камеры.
 */
const unsigned int inter_frame_header = 0x20U | FVM_VIDEO_SCREEN; /* Predicted ScreenVideo frame. */
const unsigned int low_bits = 6U; /* Maximum discarded RGB bits per component. */
const unsigned int opaque = 255U; /* ScreenVideo carries no alpha. */


/* EN: Append a big-endian ScreenVideo extent or compressed tile length.
 * RU: Добавить размер ScreenVideo или длину блока старшим байтом вперёд. */
void word(fvm_sol::Bytes &bytes, unsigned int value)
{
    bytes.push_back(static_cast<unsigned char>(value >> 8));
    bytes.push_back(static_cast<unsigned char>(value));
}


/* EN: Compare one tile in two same-size RGBA pictures at the encoded precision.
 * RU: Сравнить плитку двух равных по размеру RGBA кадров после квантования. */
bool unchanged(const fvm_sol::Bytes &pixels, const fvm_sol::Bytes &prior, unsigned int width,
               unsigned int x, unsigned int y, unsigned int cols, unsigned int rows)
{
    for (unsigned int row = 0; row < rows; ++row)
    {
        const size_t offset = ((y + row) * width + x) * rgba_bytes;
        if (std::memcmp(pixels.begin() + offset, prior.begin() + offset, cols * rgba_bytes))
        {
            return false;
        }
    }
    return true;
}


/* EN: Encode top-down RGBA into a timestamp-prefixed packet. A null reference forces
 * a complete picture. Otherwise zero lengths copy identical tiles from the receiver.
 * RU: Собрать пакет с меткой времени из RGBA. Без опоры отправить полный кадр.
 * Нулевая длина повторяет неизменённую плитку у получателя. */
FVM_Result screen_frame(unsigned int width, unsigned int height, const fvm_sol::Bytes &pixels,
                        const fvm_sol::Bytes *prior, fvm_sol::Bytes &packet)
{
    unsigned char tile[max_tile_bytes];
    fvm_sol::Bytes compressed(compressBound(sizeof(tile)));
    packet.clear();
    packet.reserve(video_header_size);
    packet.resize(stamp_bytes);
    packet.push_back(prior ? inter_frame_header : key_frame_header);
    word(packet, tile_code | width);
    word(packet, tile_code | height);
    for (unsigned int y = 0; y < height; y += tile_edge)
    {
        const unsigned int rows = height - y < tile_edge ? height - y : tile_edge;
        for (unsigned int x = 0; x < width; x += tile_edge)
        {
            const unsigned int cols = width - x < tile_edge ? width - x : tile_edge;
            if (prior && unchanged(pixels, *prior, width, x, height - y - rows, cols, rows))
            {
                word(packet, 0);
                continue;
            }
            unsigned char *destination = tile;
            for (unsigned int row = 0; row < rows; ++row)
            {
                const unsigned char *source = pixels.begin() + ((height - 1U - y - row) * width + x) * rgba_bytes;
                for (unsigned int col = 0; col < cols; ++col, source += rgba_bytes, destination += rgb_bytes)
                {
                    destination[0] = source[2];
                    destination[1] = source[1];
                    destination[2] = source[0];
                }
            }
            unsigned long used = compressed.size();
            const int result = compress2(compressed.begin(), &used, tile, cols * rows * rgb_bytes, Z_BEST_SPEED);
            if (result != Z_OK)
            {
                return result == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_UNSUPPORTED;
            }
            word(packet, static_cast<unsigned int>(used));
            const size_t start = packet.size();
            if (start + used > packet.capacity())
            {
                const size_t growth = packet.capacity() * 2;
                packet.reserve(growth > start + used ? growth : start + used);
            }
            packet.resize(start + used);
            std::memcpy(packet.begin() + start, compressed.begin(), used);
        }
    }
    return packet.size() > video_header_size ? FVM_OK : FVM_UNSUPPORTED;
}


/* EN: Produce the exact receiver RGB image for the selected number of discarded low bits.
 * RU: Получить точный RGB кадр у получателя после удаления младших битов. */
void quantize(const fvm_sol::Bytes &pixels, unsigned int discard, fvm_sol::Bytes &encoded)
{
    const unsigned int mask = opaque << discard;
    encoded.resize(pixels.size());
    for (size_t i = 0; i < pixels.size(); i += rgba_bytes)
    {
        for (size_t channel = 0; channel < rgb_bytes; ++channel)
        {
            encoded[i + channel] = static_cast<unsigned char>(pixels[i + channel] & mask);
        }
        encoded[i + rgb_bytes] = opaque;
    }
}


/* EN: Try full precision first in automatic mode, then lower precision if one
 * picture exceeds its frame budget. Bound encoding work to three attempts.
 * RU: В автоматическом режиме начать с полной точности и снижать её при
 * превышении бюджета кадра. Ограничить работу тремя попытками. */
FVM_Result encode_picture(const fvm_camera::State &source, const fvm_sol::Bytes *prior,
                          fvm_sol::Bytes &encoded, fvm_sol::Bytes &packet)
{
    const double fps = source.mode.fps > 0 ? source.mode.fps : FVM_CAMERA_DEFAULT_FPS;
    const double budget = source.bandwidth / fps;
    const unsigned int step = low_bits / 2;
    unsigned int discard = source.quality ?
        low_bits * (FVM_CAMERA_MAX_QUALITY - source.quality) / (FVM_CAMERA_MAX_QUALITY - 1) : 0;
    for (;;)
    {
        quantize(source.pixels, discard, encoded);
        const FVM_Result result = screen_frame(source.width, source.height, encoded, prior, packet);
        if (result != FVM_OK || source.quality || !source.bandwidth ||
            packet.size() - stamp_bytes <= budget || discard == low_bits)
        {
            return result;
        }
        discard += step;
    }
}
