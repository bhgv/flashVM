/* Copyright (c) 2026 bhgv
 * EN: Copy live MovieClip identities, ancestry and source coordinates for the debugger.
 * RU: Копировать идентификаторы, родителей и позиции исходников живых MovieClip для отладчика.
 */
#ifndef FVM_DEBUG_CLIP_TREE_HPP
#define FVM_DEBUG_CLIP_TREE_HPP
#include "flashvm/value.h"
#include "../../details/hash_table.hpp"
#include "../../details/vector.hpp"
#include "../../details/string.hpp"
#include "../../render/movie_raster_debug.hpp"


/* EN: Assign a stable numeric ID to a script-visible clip on the owning VM.
 * RU: Назначить стабильный числовой ID доступному скрипту клипу в потоке VM. */
unsigned long fvm_debug_clip_id(FVM_Context *context, FVM_Object *clip);


/* EN: Copied instance and timeline information. / RU: Копия данных экземпляра и шкалы. */
struct FVM_DebugClipRow
{
    unsigned long id;          /* Stable instance identity within this guest. */
    unsigned long parent;      /* Parent identifier, zero for the stage. */
    unsigned int frame;        /* Current local playhead. */
    unsigned int total;        /* Number of local frames. */
    long depth;                /* Signed native display depth. */
    unsigned long source_unit; /* Catalog selector of the first mapped current action, or zero. */
    unsigned long source_line; /* One-based line in the selected source. */
    const char *origin;        /* Static origin label. */
    fvm_detail::string name;   /* Copied runtime instance name. */
    fvm_detail::string path;   /* Copied source label for the local frame. */
};


/* EN: Snapshot without script callbacks, then inspect its detached raster.
 * RU: Снять состояние без вызовов скрипта и прочитать независимый растр. */
class FVM_DebugClipTree
{
    fvm_detail::vector<FVM_DebugClipRow> rows_;      /* Copied rows in painter order. */
    fvm_detail::map<unsigned long, size_t> by_id_;   /* Index of each present clip. */
    bool truncated_;                               /* A bounded structural capture left more rows. */

    /* [GC:] EN: Read one rooted clip and its raw children, excluding static art.
     * RU: Прочитать удержанный клип и его дочерние экземпляры, пропуская графику. */
    void capture(FVM_Context *context, FVM_Object *clip, unsigned long parent, unsigned int level);

  public:

    /* EN: Prepare an empty tree. / RU: Подготовить пустое дерево. */
    FVM_DebugClipTree() : truncated_(false) {}

    /* [GC:] EN: Read the rooted display list on the context owner.
     * RU: Прочитать удержанный список сцены в потоке владельца. */
    void capture(FVM_Context *context, FVM_Object *root);

    /* EN: Encode bounded rows for the editor. / RU: Закодировать строки для редактора. */
    void encode(fvm_detail::vector<char> &bytes) const;

    /* EN: Test whether id is still present. / RU: Проверить, остался ли экземпляр в дереве. */
    bool contains(unsigned long id) const;

    /* EN: Find a painted clip under a stage pixel within the focused subtree.
     * RU: Найти нарисованный клип под пикселем в выбранном поддереве. */
    unsigned long pick(const FVM_MovieRaster *raster, unsigned long focus, int x, int y) const;
};

#endif
