/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind the verified movie and its execution state to managed clip content.
 * RU: Привязка проверенного фильма и состояния исполнения к содержимому клипа.
 */
#ifndef FVM_AVM2_DOMAIN_RESOURCE_HPP
#define FVM_AVM2_DOMAIN_RESOURCE_HPP
#include "initializer.hpp"


/* [GC:] EN: Transfer an enabled AVM2 plan into a new context-owned resource. On success
 * out must be rooted or published by the caller before entering a safe point.
 * RU: Передать активный план AVM2 в ресурс контекста. При успехе вызывающий удерживает
 * или публикует out до входа в безопасную точку. */
FVM_Result fvm_avm2_make_domain(FVM_Context *context, FVM_AVM2Movie &plan, FVM_Object **out);


/* [GC:] EN: Bind same-context clip content and its dictionary to domain's movie plan.
 * RU: Связать содержимое клипа и его словарь с планом домена того же контекста. */
void fvm_avm2_bind_domain(FVM_Object *content, FVM_Object *library, FVM_Object *domain);


/* [GC:] EN: Give private clip content the same-context domain while retaining its artwork dictionary.
 * RU: Связать содержимое клипа с доменом того же контекста, сохранив словарь графики. */
void fvm_avm2_bind_timeline(FVM_Object *content, FVM_Object *domain);


/* EN: Read private clip content's domain without invoking script.
 * RU: Получить домен закрытого содержимого клипа без вызова скрипта. */
FVM_Object *fvm_avm2_bound_domain(const FVM_Object *content);


/* EN: Get the timeline domain of a root or a clip from its native dictionary.
 * RU: Получить домен шкалы корня или клипа из его нативного словаря. */
FVM_Object *fvm_avm2_timeline_domain(const FVM_Object *content);


/* EN: Access an owner-thread domain plan from its managed resource.
 * RU: Получить план домена из управляемого ресурса в потоке владельца. */
FVM_AVM2Movie *fvm_avm2_domain_plan(const FVM_Object *domain);


/* [GC:] EN: Borrow the declaring plan while the same-context class value is rooted.
 * RU: Заимствовать план объявления, пока удерживается класс этого контекста. */
FVM_AVM2Movie *fvm_avm2_class_domain(FVM_Context *context, const FVM_Value &value);


/* EN: Report retained ABC and plan bytes for the import session's budget.
 * RU: Вернуть объём байтов ABC и плана для лимита импорта. */
size_t fvm_avm2_domain_bytes(const FVM_AVM2Movie &movie);


/* [GC:] EN: Count and visit rooted script values in a domain resource on its owner.
 * RU: Посчитать и обойти удерживаемые значения скриптов домена у владельца. */
size_t fvm_avm2_domain_edges(const FVM_Object *domain, bool versions);
void fvm_avm2_visit_domain(const FVM_Object *domain, const FVM_GCVisitor &visitor);
#endif
