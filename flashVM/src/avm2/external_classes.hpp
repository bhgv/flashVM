/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve and traverse verified class ancestry across application-domain plans.
 * RU: Разрешать и обходить проверенную иерархию классов между планами одного домена приложений.
 */
#ifndef FVM_AVM2_EXTERNAL_CLASSES_HPP
#define FVM_AVM2_EXTERNAL_CLASSES_HPP /* Cross-plan class metadata and public traits. */
#include "class_layout.hpp"

namespace fvm_avm2
{
struct Linker;
struct Block;


/* EN: Resolve an exact public ABC name in the loader scope without executing the exporting script.
 * RU: Разрешить точное открытое имя ABC в области загрузчика без выполнения скрипта-экспортёра. */
FVM_Result resolve_external_definition(Linker &linker, const Block &block, unsigned long name, ExternalBase &out);


/* EN: Locate a public inherited numeric slot in its defining plan.
 * RU: Указать открытый числовой слот в объявившем его плане. */
struct ForeignSlot
{
    FVM_AVM2Movie *movie; /* Defining plan, or null when the slot is unavailable. */
    size_t index;       /* Field ordinal within movie. */
};


/* EN: Resolve name in linker's existing application scope as a public, visible base for klass.
 * RU: Разрешить name в существующем домене приложений как открытый видимый базовый класс klass. */
FVM_Result link_external_base(Linker &linker, const Block &block, unsigned long name, Class &klass);


/* EN: Verify an override against the retained method signature in another plan.
 * RU: Проверить переопределение по сохранённой сигнатуре метода из другого плана. */
FVM_Result verify_external_override(Linker &linker, const ClassMember &inherited, size_t overriding);


/* EN: Compare already published method or accessor signatures, including exact imported types.
 * RU: Сравнить опубликованные сигнатуры методов и аксессоров с учётом точных импортированных типов. */
FVM_Result compare_external_methods(const ClassMember &required, const ClassMember &implementation);


/* EN: Return the immediate parent of index, in this plan or the retained external plan.
 * RU: Получить непосредственный базовый класс index в данном или удерживаемом внешнем плане. */
ExternalBase parent_class(FVM_AVM2Movie &movie, size_t index);


/* EN: Return the first ancestor outside movie or an empty reference.
 * RU: Получить первого предка index за пределами movie либо пустую ссылку. */
ExternalBase foreign_ancestor(const FVM_AVM2Movie &movie, size_t index);


/* EN: Look up a public name in the instance lineage, including retained external bases.
 * The returned member belongs to its defining plan.
 * RU: Найти открытое имя в иерархии экземпляра, включая внешние базы.
 * Член принадлежит объявившему его плану. */
const ClassMember *inherited_public_member(const FVM_AVM2Movie &movie, size_t index, const TraitKey &key,
                                          MemberAccess access);


/* EN: Resolve id in retained base plans, where only public slots are visible to movie.
 * RU: Найти id в удерживаемых планах базы, из которых movie видит открытые слоты. */
ForeignSlot foreign_instance_slot(const FVM_AVM2Movie &movie, size_t index, unsigned long id);
}
#endif
