/* Copyright (c) 2026 bhgv
 * EN: Private decoder backends for embedded SWF frames.
 * RU: Закрытые реализации декодирования кадров SWF.
 */
#ifndef FVM_SWF_VIDEO_BACKENDS_HPP /* Exclude repeated declarations. */
#define FVM_SWF_VIDEO_BACKENDS_HPP /* Guard codec implementation declarations. */
#include "avc_decoder.hpp" /* Shared packet bounds and timed decoder contract. */

struct FVM_FFmpegVideo; /* Owner-thread history for one FFmpeg stream. */
struct FVM_ScreenVideo; /* Owner-thread history for one ZLIB ScreenVideo stream. */

/* EN: Check for a compiled FFmpeg codec. / RU: Проверить наличие кодека FFmpeg. */
bool fvm_ffmpeg_video_has(unsigned codec); /* Declare the native backend entry above. */

/* EN: Create one FFmpeg decoder in out. / RU: Создать декодер FFmpeg в out. */
FVM_Result fvm_ffmpeg_video_create(unsigned codec, unsigned width, unsigned height, unsigned deblocking, /* Implement the backend contract documented above. */
    FVM_FFmpegVideo **out, unsigned adjustment); /* Provide the destination for the transferred backend owner. */

/* EN: AVC uses counted configuration and independent send/receive timing.
 * RU: AVC использует счётную конфигурацию и раздельную отправку/приём. */
bool fvm_ffmpeg_avc_has();
FVM_Result fvm_ffmpeg_avc_create(const unsigned char *config, size_t size, FVM_FFmpegVideo **out);
FVM_Result fvm_ffmpeg_avc_send(FVM_FFmpegVideo *decoder, const unsigned char *packet,
                               size_t size, unsigned long dts, double pts, bool key);
FVM_Result fvm_ffmpeg_avc_receive(FVM_FFmpegVideo *decoder, FVM_AVCReceive &state, double &timestamp);

/* EN: Release decoder and history. / RU: Освободить декодер и историю. */
void fvm_ffmpeg_video_destroy(FVM_FFmpegVideo *decoder); /* Declare the native backend entry above. */

/* EN: Decode the next packet. / RU: Декодировать следующий пакет. */
FVM_Result fvm_ffmpeg_video_push(FVM_FFmpegVideo *decoder, const unsigned char *packet, size_t size, bool &decoded); /* Declare the native backend entry above. */

/* EN: Copy the latest picture as RGBA. / RU: Скопировать последний кадр в RGBA. */
FVM_Result fvm_ffmpeg_video_pixels(FVM_FFmpegVideo *decoder, fvm_detail::vector<unsigned char> &out); /* Declare the native backend entry above. */

/* EN: Read the latest picture's bounded extent. / RU: Получить ограниченные размеры последнего кадра. */
FVM_Result fvm_ffmpeg_video_extent(FVM_FFmpegVideo *decoder, unsigned &width, unsigned &height);


/* EN: Set the deblocking preference for later packets. / RU: Задать режим устранения блочности. */
void fvm_ffmpeg_video_deblocking(FVM_FFmpegVideo *decoder, unsigned deblocking); /* Declare the native backend entry above. */

/* EN: Create an empty ScreenVideo history of the specified size.
 * RU: Создать пустое состояние ScreenVideo заданного размера. */
FVM_Result fvm_screen_video_create(unsigned width, unsigned height, FVM_ScreenVideo **out); /* Declare the native backend entry above. */

/* EN: Release all stored ScreenVideo pixels. / RU: Освободить пиксели ScreenVideo. */
void fvm_screen_video_destroy(FVM_ScreenVideo *decoder); /* Declare the native backend entry above. */

/* EN: Replace the picture only after decoding all ScreenVideo blocks.
 * RU: Заменить кадр только после успешного декодирования всех блоков ScreenVideo. */
FVM_Result fvm_screen_video_push(FVM_ScreenVideo *decoder, const unsigned char *packet, size_t size, bool &decoded); /* Declare the native backend entry above. */

/* EN: Copy the latest ScreenVideo picture as RGBA. / RU: Скопировать последний кадр ScreenVideo в RGBA. */
FVM_Result fvm_screen_video_pixels(FVM_ScreenVideo *decoder, fvm_detail::vector<unsigned char> &out); /* Declare the native backend entry above. */
#endif /* Close the conditional implementation or include guard. */
