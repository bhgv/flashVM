/* Copyright (c) 2026 bhgv
 * EN: Map private native project debugger units to standard ABC debugfile names.
 * RU: Сопоставлять единицы проекта отладчика со штатными именами ABC debugfile.
 */
#ifndef FVM_PREVIEW_ABC_SOURCES_HPP
#define FVM_PREVIEW_ABC_SOURCES_HPP
#include "flashvm/value.h"
#include "../../details/string.hpp"
#include "../../details/vector.hpp"


/* EN: Owned logical paths for one immutable preview session.
 * RU: Собственные логические пути одного неизменяемого сеанса просмотра. */
struct FVM_AbcPreviewSources
{
    fvm_detail::vector<fvm_detail::string> paths; /* ABC paths in one-based editor unit order. */


    /* EN: Recognize and copy the path index from borrowed bytes. Return one for
     * an index, zero for other symbols or -1 for an invalid index.
     * RU: Распознать и скопировать индекс путей. Вернуть один для индекса,
     * ноль для других символов или -1 для повреждённого индекса. */
    int read(const fvm_detail::vector<unsigned char> &symbols);


    /* EN: Return a borrowed ABC name, or NULL for a missing unit.
     * RU: Вернуть заимствованное имя ABC либо NULL для отсутствующей единицы. */
    const char *path(unsigned long unit) const;


    /* EN: Match a counted ABC filename to its one-based editor unit.
     * RU: Сопоставить имя ABC с длиной и номер единицы редактора от единицы. */
    unsigned long unit(const char *source, size_t size) const;
};


/* EN: Check an exact debugfile and line in the verified ABC plan of the borrowed
 * guest root. The guest owner calls this while the root is live.
 * RU: Проверить точные debugfile и строку в проверенном плане ABC корня гостя.
 * Вызывает владелец гостя, пока корень удерживается. */
bool fvm_preview_has_abc_line(FVM_Object *root, const char *path, unsigned long line);

#endif
