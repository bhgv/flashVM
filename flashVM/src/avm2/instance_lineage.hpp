/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep authored instance fields in the plan that assigned their ordinals.
 * RU: Хранить поля экземпляра в плане, назначившем их номера.
 */
#ifndef FVM_AVM2_INSTANCE_LINEAGE_HPP
#define FVM_AVM2_INSTANCE_LINEAGE_HPP
#include "instance.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Initialize inherited field tables, using a distinct rooted table at each plan boundary.
 * RU: Инициализировать унаследованные поля с отдельной укоренённой таблицей для каждого плана. */
FVM_Result initialize_instance_lineage(FVM_AVM2Movie &movie, size_t index, FVM_Object &storage,
                                      FVM_ExecutionWorkScope &work);


/* EN: Find the field table and nearest class of this instance in movie.
 * RU: Найти таблицу полей и ближайший класс данного экземпляра в movie. */
Instance project_instance(const FVM_AVM2Movie &movie, FVM_Object *storage);
}
#endif
