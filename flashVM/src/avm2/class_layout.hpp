/* Copyright (c) 2026 bhgv
 * EN: Look up a verified class lineage, fixed slot or inherited trait.
 * RU: Искать в проверенной иерархии классов, фиксированных слотах и унаследованных членах.
 */
#ifndef FVM_AVM2_CLASS_LAYOUT_HPP
#define FVM_AVM2_CLASS_LAYOUT_HPP
#include "initializer.hpp"

namespace fvm_avm2
{
enum InterfaceAlias
{
    InterfaceRead = 1U,  /* Resolve an interface method or getter via its public name. */
    InterfaceWrite = 2U  /* Resolve an interface setter via its public name. */
};

enum MemberAccess
{
    ReadMember,  /* Field, method or getter. */
    WriteMember, /* Field or setter. */
    AnyMember    /* Lexical name lookup without a requested side. */
};


/* EN: Borrow an exact class identity. / RU: Заимствовать точную идентичность класса. */
struct ClassLocation
{
    const FVM_AVM2Movie *movie; /* Declaring plan or null. */
    size_t index;              /* Class index in the declaring plan. */
};


/* EN: Map a verified protected namespace onto its local or lexical ancestor owner.
 * RU: Сопоставить защищённое пространство его локальному либо лексическому владельцу. */
ClassLocation protected_namespace_owner(const FVM_AVM2Movie &movie, size_t lexical, size_t space);


/* EN: Resolve an exact protected declaration after checking lexical and receiving lineages.
 * RU: Найти точное защищённое объявление после проверки лексической области и получателя. */
const ClassMember *qualified_protected_member(const FVM_AVM2Movie &movie, size_t lexical, const ExternalBase &first,
                                             const ClassLocation &owner, const TraitKey &key, MemberAccess access,
                                             size_t &distance);


/* EN: Resolve a qualified key and its declaring distance, including verified interface aliases.
 * RU: Найти квалифицированный ключ и расстояние до объявления, учитывая проверенные имена интерфейсов. */
const ClassMember *qualified_class_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical,
                                          TraitKey key, MemberAccess access, bool statics, size_t &distance,
                                          const ExternalBase *protected_start);


/* EN: Check whether actual is expected or an authored subclass in this movie.
 * RU: Проверить, является ли actual классом expected либо его подклассом в этом фильме. */
bool is_subclass(const FVM_AVM2Movie &movie, size_t actual, size_t expected);


/* EN: Match an instance class to an authored class or implemented interface in movie.
 * RU: Сопоставить класс экземпляра авторскому классу или реализованному интерфейсу в movie. */
bool matches_instance_type(const FVM_AVM2Movie &movie, size_t actual, size_t expected);


/* EN: Find a named member from first, using lexical for visibility. On a
 * match, distance if supplied receives the number of base classes traversed.
 * RU: Найти член с учётом видимости из lexical. При совпадении записать
 * в переданный distance число переходов к базовому классу от first. */
const ClassMember *named_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical,
                               const TraitKey &key, MemberAccess access, size_t *distance = 0);


/* EN: Find an inherited protected declaration by name for an already checked lineage.
 * RU: Найти унаследованное защищённое объявление в уже проверенной иерархии. */
const ClassMember *inherited_protected_member(const FVM_AVM2Movie &movie, size_t first, const TraitKey &key,
                                              MemberAccess access, size_t *distance = 0);


/* EN: Resolve one member of the exact class object with lexical visibility.
 * RU: Разрешить член указанного объекта класса с учётом лексической видимости. */
const ClassMember *static_member(const FVM_AVM2Movie &movie, size_t owner, size_t lexical,
                                 const TraitKey &key, MemberAccess access);


/* EN: Find an unambiguous name in the instance lineage or on the exact class object.
 * A supplied protected_start identifies the actual receiver or the lexical parent for protected lookup.
 * RU: Найти однозначное имя в иерархии экземпляра либо у указанного объекта класса.
 * protected_start указывает фактический класс получателя или лексического предка для защищённого доступа. */
FVM_Result find_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical, const Property &name,
                        MemberAccess access, const ClassMember *&out, bool statics = false,
                        const ExternalBase *protected_start = 0);


/* EN: Read a slot ID from a verified class object with numeric access rights.
 * RU: Прочитать номер слота объекта класса с учётом прав числового доступа. */
size_t static_slot(const FVM_AVM2Movie &movie, size_t owner, size_t lexical, unsigned long id);


/* EN: Map a verified numeric slot to a field reachable from the lexical class.
 * RU: Сопоставить числовой слот с полем, доступным лексическому классу. */
size_t instance_slot(const FVM_AVM2Movie &movie, size_t lexical, unsigned long id);

/* EN: Resolve an explicitly typed receiver's slot from the current lexical class.
 * A foreign layout exposes only public numeric slots.
 * RU: Найти слот типизированного объекта из текущего лексического класса.
 * В чужой схеме доступны только открытые числовые слоты. */
size_t typed_instance_slot(const FVM_AVM2Movie &movie, size_t actual, size_t lexical, unsigned long id);
}
#endif
