/* Independent C99 SWO1/SWA1 linker API. No compiler or VM headers required. */
#ifndef SWL_H
#define SWL_H
/* SWO/SWA/SWF lengths and bit writers describe octets, never host-wide chars. */
#include <limits.h>

#if CHAR_BIT != 8 || INT_MAX < 2147483647
#error "SWL requires 8-bit bytes and at least 32-bit int"
#endif
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif
typedef struct SwlContext SwlContext;


/* Return nonzero only after consuming all bytes. Called once per emission. */
typedef int (*SwlWriter)(void *user, const unsigned char *bytes, size_t size);


typedef struct
{
    unsigned width, height;       /* Stage dimensions in pixels; accepted range is 1..3276. */
    unsigned frames_per_second;   /* Integer SWF rate, 1..255 frames/second. */
    int allow_flashvm_extensions; /* Explicit opt-in for nonstandard object capabilities. */
} SwlOptions;


typedef struct
{
    const unsigned char *data; /* Borrowed bytes; add/archive operations copy what they retain. */
    size_t size;               /* Exact byte count, never inferred from a string terminator. */
} SwlObject;


/* Context owns copies of accepted inputs; caller retains every input buffer.
     * Distinct contexts are independent. Do not share a context concurrently. */
SwlContext *swl_create(const SwlOptions *options);


void swl_destroy(SwlContext *context);


/* Failed adds leave the context unchanged. Every public operation returns
     * 1 success/0 failure, with a caller-owned diagnostic buffer (may be NULL/0). */
int swl_add_object(SwlContext *, const void *, size_t, char *, size_t);


int swl_add_archive(SwlContext *, const void *, size_t, char *, size_t);


/* Named resources are exported; JPEG is wrapped in a bitmap-filled shape. */
int swl_add_jpeg(SwlContext *, const char *name, const void *, size_t, char *, size_t);


int swl_add_wav(SwlContext *, const char *name, const void *, size_t, char *, size_t);


/* EN: Import one filled, origin-aligned rectangle from a bounded SVG document.
 * RU: Импортировать закрашенный прямоугольник из SVG с началом в (0, 0). */
int swl_add_svg(SwlContext *, const char *name, const void *, size_t, char *, size_t);


int swl_add_rect(SwlContext *, const char *name, unsigned width, unsigned height, uint32_t rgba, char *, size_t);


int swl_place(SwlContext *, const char *name, unsigned x, unsigned y, unsigned depth, char *, size_t);


int swl_play(SwlContext *, const char *name, char *, size_t);


/* Emit one complete SWF 8 with a CWS header and zlib-compressed body. */
int swl_emit(SwlContext *, SwlWriter, void *, char *, size_t);


/* EN: Emit an FWS movie with the same callback and error contract as swl_emit.
 * RU: Выдать FWS с теми же правилами обратного вызова и ошибок, что у swl_emit. */
int swl_emit_uncompressed(SwlContext *, SwlWriter, void *, char *, size_t);


#define SWL_ABC_MIN_VERSION 9U /* Earliest ABC target / Первая версия ABC. */
#define SWL_ABC_MAX_VERSION 43U /* Player ceiling / Верхняя граница Player. */
#define SWL_ZWS_MIN_VERSION 13U /* Earliest LZMA SWF / Первая версия LZMA SWF. */
#define SWL_ZWS_MAX_BYTES (64U * 1024U * 1024U) /* Full input/output container. / Весь контейнер. */


/* EN: Return nonzero if this build contains the encoder.
 * RU: Ненулевой результат, если кодировщик включён в сборку. */
int swl_zws_available(void);


/* EN: Encode a counted FWS13..43 as ZWS; no change to SWF version, tags or ABC.
 * Input and output capped at 64 MiB. Validates wire header, not tag semantics.
 * Writer called once only after successful complete encoding; returns 1/0.
 * RU: Закодировать FWS13..43 с точной длиной в ZWS, не меняя версию, теги и ABC.
 * Вход и выход до 64 МиБ. Проверяется заголовок, не семантика тегов.
 * writer вызывается один раз после полной кодировки; результат 1/0. */
int swl_encode_zws(const void *fws, size_t size, SwlWriter writer, void *user,
    char *error, size_t capacity);


/* EN: One compiled ABC 46.16 block and its DoABC header fields.
 * RU: Скомпилированный блок ABC 46.16 и его поля заголовка DoABC. */
typedef struct
{
    const unsigned char *data; /* Borrowed ABC bytes. / Заимствованные байты ABC. */
    size_t size;               /* Exact byte count. / Точная длина в байтах. */
    const char *name;          /* UTF-8 diagnostic name, or NULL for empty. / Имя UTF-8 или NULL. */
    int lazy;                  /* 0 to initialize on load, 1 on lookup. / 0 при загрузке, 1 при поиске. */
} SwlAbcBlock;


/* EN: Package blocks in caller order in a one-frame SWF 9. Use default stage
 * dimensions/rate when options is NULL. document_class names the optional ID 0
 * binding. compressed selects FWS (0) or CWS (1). Call writer(user, bytes, size)
 * once with borrowed output. Return 1 on success, or 0 with error/capacity.
 * RU: Упаковать blocks по порядку в один кадр SWF 9. При options == NULL
 * использовать стандартный размер и частоту. document_class задаёт необязательную
 * привязку ID 0. compressed выбирает FWS (0) или CWS (1). Вызвать writer
 * с user и заимствованным SWF один раз. Вернуть 1 при успехе или 0 с error/capacity. */
int swl_link_abc_movie(const SwlOptions *options, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, int compressed, SwlWriter writer, void *user, char *error, size_t capacity);


/* EN: Link borrowed ABC blocks to an existing SWLP1 timeline and dictionary.
 * The plan supplies frame count, rate, scenes, labels, placements and assets. Existing
 * AVM1 action and button records are invalid in this profile. Use the same
 * document binding, writer and error contract as swl_link_abc_movie.
 * RU: Связать заимствованные блоки ABC с таймлайном и словарём SWLP1.
 * План задаёт число кадров, частоту, сцены, метки, размещения и ресурсы. Записи
 * действий и кнопок AVM1 недопустимы. Правила класса документа, writer и
 * диагностики совпадают с swl_link_abc_movie. */
int swl_link_abc_scene(const void *plan, size_t size, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, int compressed, SwlWriter writer, void *user, char *error, size_t capacity);


#define SWL_SCENE_PLAN_LIMIT (32U * 1024U * 1024U) /* Counted scene plan bytes. / Байты плана. */
#define SWL_SCENE_MOVIE_LIMIT (4U * 1024U * 1024U) /* Decoded authored SWF bytes. / Байты SWF без сжатия. */


/* EN: Link counted SWLP1 plan/size in memory. compressed is 0 for FWS or 1
 * for CWS. Call writer(user, bytes, size) once, borrowing bytes during the
 * callback. Return 1 on success, or 0 with optional error/capacity diagnostic.
 * There is no filesystem access, global state, or action execution.
 * RU: Собрать в памяти план SWLP1 из plan/size. compressed равен 0 для FWS
 * или 1 для CWS. Вызвать writer(user, bytes, size) один раз с заимствованными
 * байтами. Вернуть 1 при успехе или 0 с доступной диагностикой error/capacity.
 * Файлы, глобальное состояние и исполнение действий не используются. */
int swl_link_scene(const void *plan, size_t size, int compressed, SwlWriter writer,
    void *user, char *error, size_t capacity);


/* EN: Consume the matched FWS and optional SWD during this call. Copy any
 * bytes retained beyond it. Return zero to report an output failure.
 * RU: Принять пару FWS и необязательного SWD. Скопировать сохраняемые
 * байты до возврата. Вернуть ноль при ошибке вывода. */
typedef int (*SwlDebugWriter)(void *user, const unsigned char *fws, size_t fws_size,
    const unsigned char *swd, size_t swd_size);


/* EN: Match a linked FWS to its View source manifest ("unit hex-source" rows).
 * Call writer once with FWS containing a DebugID and matching SWD, or with
 * original FWS and no SWD if there are no source markers. Inputs are borrowed.
 * Return 1 on success or 0 with an optional error/capacity diagnostic.
 * RU: Связать FWS и список исходников View (строки «номер hex-исходника»).
 * Вызвать writer с FWS, DebugID и соответствующим SWD либо с исходным FWS
 * без SWD при отсутствии меток. Входы заимствованы. Вернуть 1 при успехе
 * либо 0 с необязательной диагностикой в error/capacity. */
int swl_build_swd(const void *fws, size_t fws_size, const char *manifest, size_t manifest_size,
    SwlDebugWriter writer, void *user, char *error, size_t capacity);


/* EN: Measure one counted MLQCZ path terminated by ';'. Return 1 and
 * write control-point bounds [x0,y0,x1,y1] in pixels, or return 0 and
 * leave box unchanged. Path data is borrowed for this call.
 * RU: Измерить контур MLQCZ с конечным ';'. Вернуть 1 и записать рамку
 * управляющих точек в пикселях, либо 0, сохранив box. Контур заимствован. */
int swl_scene_bounds(const void *path, size_t size, double box[4]);


/* Validated module metadata. No bytecode or context ownership is transferred. */
typedef struct
{
    const char *name;      /* Borrowed NUL-terminated name, valid during callback only. */
    size_t code_size;      /* AVM1 bytes including the final ActionEnd. */
    unsigned requirements; /* SWO1 capability mask: bit 0 requires FlashVM channels. */
} SwlModuleInfo;


/* Return zero to stop visiting and report failure. Copy metadata you retain. */
typedef int (*SwlModuleVisitor)(void *user, const SwlModuleInfo *module);


/* Inspect one SWO1 or SWA1 buffer, selected by magic. Validate the ENTIRE input
     * before the first callback. Visits are in archive order; extension requirements
     * are reported without authorizing execution. No filesystem, output or shared
     * context state. Callback cancellation cannot undo earlier caller side effects.
     * Return 1 on complete visitation, 0 on invalid input/allocation/cancellation.
     * NULL visitor is invalid; NULL/zero diagnostic storage is permitted. */
int swl_inspect(const void *, size_t, SwlModuleVisitor, void *, char *, size_t);


/* Whole-member archive, no implicit search path or lazy symbol resolution. */
int swl_archive(const SwlObject *, size_t, SwlWriter, void *, char *, size_t);
/* EN: Explicit wire encoding for ABC packaging. Old APIs stay unchanged.
 * RU: Явное представление контейнера ABC. Старые API не изменяются. */
typedef enum
{
    SWL_ABC_FWS = 0, /* Uncompressed / Без сжатия. */
    SWL_ABC_CWS = 1, /* zlib / zlib. */
    SWL_ABC_ZWS = 2, /* Raw LZMA1, SWF13..43 / LZMA1, SWF13..43. */
    SWL_ABC_AIR_FWS = 16, /* Explicit AIR, uncompressed / Явный AIR без сжатия. */
    SWL_ABC_AIR_CWS = 17  /* Explicit AIR, zlib / Явный AIR с zlib. */
} SwlAbcEncoding;


/* EN: Return one only for SWF 44, 50 and 51 in the explicit AIR encodings.
 * RU: Вернуть единицу только для SWF 44, 50 и 51 в явных форматах AIR. */
int swl_is_air_target(unsigned swf_version);


/* EN: Author a one-frame ABC 46.16 movie for Player SWF 9..43 or explicit AIR SWF 44/50/51.
 * FWS/CWS work for all admitted versions; ZWS requires 13..43 and the built encoder.
 * The tag set and ABC bytes do not change with the target version. This is
 * container selection, not validation of the ABC's native API requirements.
 * No writer call on invalid target/encoding or failed linking/compression.
 * RU: Создать однокадровый фильм ABC 46.16 для Player SWF 9..43 или явно выбранного AIR SWF 44/50/51.
 * FWS/CWS для всех допустимых версий; ZWS требует 13..43 и включённый кодировщик.
 * Набор тегов и ABC не меняются с версией. Это выбор контейнера, а не
 * проверка требований ABC к нативному API. При ошибке writer не вызывается. */
int swl_link_abc_movie_ex(const SwlOptions *options, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned swf_version, SwlAbcEncoding encoding,
    SwlWriter writer, void *user, char *error, size_t capacity);


/* EN: Link the same SWLP1 plan for Player SWF9..43 or AIR SWF44/50/51. Winding
 * shapes require at least SWF10; reject a lower target before writer.
 * ZWS requires SWF13..43 and the encoder. No silent version promotion.
 * RU: Собрать тот же SWLP1 для Player SWF9..43 или AIR SWF44/50/51. Фигуры winding
 * требуют как минимум SWF10; меньшая версия отвергается до writer.
 * ZWS требует SWF13..43 и кодировщик. Не повышает версию неявно. */
int swl_link_abc_scene_ex(const void *plan, size_t size, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned swf_version, SwlAbcEncoding encoding,
    SwlWriter writer, void *user, char *error, size_t capacity);


#ifdef __cplusplus
}
#endif
#endif
