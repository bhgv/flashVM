/* Copyright (c) 2026 bhgv
 * EN: Own decoded FLV audio and publish bounded PCM slices on the VM thread.
 * RU: Хранить декодированный звук FLV и выдавать ограниченные части PCM в потоке VM.
 */
#ifndef FVM_FLV_AUDIO_HPP
#define FVM_FLV_AUDIO_HPP /* Guard the private FLV audio owner state. */

#include "../../details/vector.hpp"
#include "../../swf/script_sound.h"
#include "flashvm/flashvm.h"

struct FVM_SWFMP3Decoder;
struct FVM_SWFSoundInfo;
class FVM_ExecutionWorkScope;
struct FVM_FLVCodec;


/* [GC:] EN: Retain native audio only, without holding the VM or script objects.
 * RU: Хранить только нативный звук без ссылок на VM и объекты ActionScript. */
class FVM_FLVAudio
{
    fvm_detail::vector<short> pcm_;  /* Timestamp-addressable interleaved S16, including bounded gaps. */
    FVM_SWFMP3Decoder *decoder_;     /* Owned MPEG reservoir, created for the first successful MP3 tag. */
    FVM_FLVCodec *aac_;             /* Owned optional AAC decoder after its sequence header. */
    FVM_FLVCodec *nellymoser_;      /* Owned optional Asao decoder with the track sample rate. */
    size_t reserved_;                /* Exact reserved PCM capacity in channel values. */
    size_t scheduled_;               /* Next source frame outside all submitted slices. */
    size_t voice_first_;             /* Source frame corresponding to zero of the current open voice. */
    unsigned long first_;            /* Timestamp of the first supported audio tag. */
    unsigned long last_;             /* Timestamp of the latest accepted audio tag. */
    unsigned long instance_;         /* Unique context-local numeric identity used by the mixer. */
    double seek_time_;               /* Requested absolute source time, or negative until an explicit seek. */
    unsigned int rate_;              /* Effective sample rate at first accepted supported tag. */
    unsigned int channels_;          /* Fixed source channel count, zero before the first supported tag. */
    double gains_[FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Current owner-side audio routing, kept across replay. */
    unsigned int format_;            /* FLV codec of the accepted track. */
    bool positioned_;                /* The requested source frame has reached the decoded buffer. */
    bool aac_unavailable_;           /* A valid sequence header could not find an AAC decoder. */
    bool active_;                    /* Previous PCM may still be mixed by the host. */
    bool stream_open_;               /* The host voice can accept additional PCM without a restart. */

    FVM_FLVAudio(const FVM_FLVAudio &);            /* Neither decoder nor mixer identity is shared. */
    FVM_FLVAudio &operator=(const FVM_FLVAudio &); /* Neither decoder nor mixer identity is shared. */


    /* EN: Round an FLV tag position to a sample frame, respecting the available audio budget.
     * RU: Округлить позицию тега FLV до номера звукового кадра с учётом лимита. */
    static bool tag_start(unsigned long elapsed, unsigned int rate, size_t current, size_t bound, size_t &start);


    /* EN: Bound and prepare a PCM append at desired source frame, converting overlap to a skip count.
     * RU: Подготовить PCM с позиции start в пределах budget, выдав число перекрывающихся кадров. */
    FVM_Result grow(size_t start, size_t frames, unsigned channels, size_t budget, size_t &skip);


    /* EN: Convert size bytes of borrowed FLV PCM/ADPCM data at start under budget and work.
     * Descriptor carries codec and word size, and channels is the validated channel count.
     * RU: Преобразовать size заимствованных байтов PCM/ADPCM из FLV с позиции start.
     * Descriptor несёт кодек и размер слова, channels задаёт проверенное число каналов. */
    FVM_Result pcm_packet(const unsigned char *data, size_t size, unsigned descriptor, unsigned channels,
                         size_t start, size_t budget, FVM_ExecutionWorkScope &work);


    /* EN: Append PCM or ADPCM info at start, within budget, and charge work on the owner thread.
     * The caller truncates the append if validation or the work budget fails.
     * RU: Добавить PCM или ADPCM из info с позиции start в пределах budget, учитывая work.
     * При ошибке проверки или исчерпании бюджета вызывающий восстанавливает прежний размер. */
    FVM_Result append_pcm(const FVM_SWFSoundInfo &info, size_t start, size_t budget, FVM_ExecutionWorkScope &work);


    /* EN: Apply a counted AAC header or decoded frame to this audio track at timestamp.
     * RU: Принять заголовок AAC или декодированную порцию звуковой дорожки с временем timestamp. */
    FVM_Result aac_packet(const unsigned char *data, size_t size, unsigned long timestamp, size_t budget);


    /* EN: Decode size borrowed bytes of FLV Asao at timestamp on context's owner thread.
     * Format and rate are supplied by the descriptor; budget bounds retained PCM. Unsupported
     * MEDIA profiles ignore the track, preserving any companion video.
     * RU: Декодировать size заимствованных байтов Asao с меткой timestamp в потоке context.
     * Format и rate заданы дескриптором, budget ограничивает PCM. Если кодек недоступен,
     * пропустить дорожку, чтобы сохранить сопутствующее видео. */
    FVM_Result nellymoser_packet(FVM_Context *context, unsigned int format, unsigned int rate, const unsigned char *data,
                                size_t size, unsigned long timestamp, size_t budget);


    /* EN: Count complete retained frames. / RU: Подсчитать сохранённые полные кадры. */
    size_t count() const;


    /* EN: Map an absolute FLV timestamp to a complete retained source frame.
     * RU: Перевести абсолютное время FLV в позицию внутри сохранённых сэмплов. */
    size_t frame_at(double time_ms) const;


    /* [GC:] EN: Keep an open mixer voice within the buffered boundary and resynchronize after underrun.
     * RU: Пополнять голос микшера до конца общего буфера и выравнивать позицию после голодания. */
    FVM_Result play_stream(FVM_Context *context, FVM_Object *root, size_t cursor, size_t boundary, bool complete);


    /* EN: Copy the current routing to a request without touching its PCM lifetime.
     * RU: Скопировать текущую матрицу в запрос без изменения времени жизни PCM. */
    void route(FVM_ScriptSoundRequest &request) const;

  public:


    /* EN: Construct an empty owner. / RU: Создать пустое состояние владельца. */
    FVM_FLVAudio();


    /* EN: Release native resources without calling the host.
     * RU: Освободить нативные ресурсы без вызова хоста. */
    ~FVM_FLVAudio();


    /* EN: Decode the counted tag at its absolute FLV timestamp; data is borrowed for this call.
     * Unsupported tracks are ignored so that their companion video stays playable.
     * RU: Декодировать заимствованный тег с абсолютным временем FLV.
     * Пропустить неподдерживаемые дорожки, чтобы сохранить воспроизведение видео. */
    FVM_Result append(FVM_Context *context, const unsigned char *data, size_t size, unsigned long timestamp);


    /* EN: Clear native parse and schedule state after stopping host playback.
     * RU: Сбросить состояние разбора и выдачи после остановки проигрывания у хоста. */
    void reset();


    /* EN: Test whether one supported audio frame is ready. / RU: Проверить наличие хотя бы одного аудиокадра. */
    bool has_samples() const;


    /* EN: Return the descriptor format of the accepted track, or zero before audio.
     * RU: Вернуть формат принятой дорожки либо ноль до получения звука. */
    unsigned int codec() const;


    /* EN: Publish the first audio timestamp in milliseconds. / RU: Вернуть время начала звука в миллисекундах. */
    unsigned long first_time() const;


    /* EN: Count the buffered audio end in milliseconds relative to origin, clamped to zero.
     * RU: Вернуть конец звукового буфера в миллисекундах от origin, с нижней границей ноль. */
    double end_time(unsigned long origin) const;


    /* EN: Prepare next PCM at time_ms relative to origin after removing the previous host voice.
     * RU: Подготовить выдачу PCM от time_ms относительно origin после удаления предыдущего голоса. */
    void seek(double time_ms, unsigned long origin);


    /* [GC:] EN: Try to publish one PCM slice on context's owner thread for target.
     * Source time is in milliseconds relative to origin and source_complete confirms download EOF.
     * A nonnegative shared_end enables video synchronization and bounds a live
     * slice to that relative time. No sample or target is retained by the callback.
     * RU: Попытаться выдать одну порцию PCM для target в потоке-владельце context.
     * Время в миллисекундах от origin, source_complete означает конец загрузки.
     * Неотрицательный shared_end включает синхронизацию с видео и ограничивает
     * выдачу при загрузке этим относительным временем. Хост не удерживает PCM и target. */
    FVM_Result play(FVM_Context *context, FVM_Object *target, double time_ms, unsigned long origin,
        bool source_complete, double shared_end = -1);


    /* [GC:] EN: Stop the submitted voice on the owner thread. Context and target are borrowed.
     * RU: Остановить выданный голос в потоке владельца. Context и target заимствованы. */
    FVM_Result stop(FVM_Context *context, FVM_Object *target);


    /* [GC:] EN: Update the stereo matrix for future output and any still-open voice.
     * RU: Изменить стереоматрицу будущего вывода и действующего голоса. */
    FVM_Result set_gains(FVM_Context *context, FVM_Object *target, const double *gains);


    /* EN: Check submitted coverage and, if drain is set, retirement of the current voice.
     * RU: Проверить полноту выдачи и при drain завершение текущего голоса. */
    bool finished(bool drain = false) const;
};
#endif
