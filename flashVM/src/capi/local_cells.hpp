/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep shared local data independent of the heaps that refer to it.
 * RU: Хранить общие локальные данные вне ссылающихся на них куч.
 */
#ifndef FVM_LOCAL_CELLS_HPP
#define FVM_LOCAL_CELLS_HPP
#include "variable_refs.hpp"

namespace fvm_avm2
{
struct WorkerGraphCapture;
}

struct FVM_LocalCell; /* Native data and a reference count protected by a port lock. */
typedef FVM_Result (*FVM_LocalCellPublish)(FVM_Context *, FVM_LocalCell &, void *); /* Optional export before slot binding. */


/* EN: Create one owned cell from initial data on the context's thread.
 * RU: Создать ячейку с одной арендой из initial в потоке контекста. */
FVM_Result fvm_local_cell_create(FVM_Context *context, const FVM_Value *initial, FVM_RefConvert convert,
                                 const FVM_RefConstraint *constraint, FVM_LocalCell **out);


/* [GC:] EN: Resolve cell's declaring type locally into out. NOT_FOUND selects the ordinary Ref path.
 * RU: Разрешить объявляющий тип cell в текущей VM. NOT_FOUND выбирает обычный путь Ref. */
FVM_Result fvm_local_cell_constraint(FVM_Context *context, const FVM_LocalCell *cell, FVM_RefConstraint &out);


/* [GC:] EN: Give holder a retained cell and its receiving plans. Consume the lease only on success.
 * RU: Передать holder удерживаемую ячейку с принимающими планами. Принять аренду только при успехе. */
FVM_Result fvm_local_cell_bind(FVM_Context *context, FVM_LocalCell *cell, FVM_Object &holder);


/* EN: Retain a caller-held cell. Release a retained cell on any thread.
 * RU: Удержать уже доступную ячейку. Освободить аренду из любого потока. */
FVM_Result fvm_local_cell_retain(FVM_LocalCell *cell);
void fvm_local_cell_release(void *cell);


/* [GC:] EN: Read a detached value on the receiver's thread. A replacement
 * is published only after serialization succeeds. Each call owns one lease.
 * RU: Прочитать отделённое значение у получателя. Замена публикуется только
 * после успешной сериализации. На время каждого вызова нужна аренда. */
FVM_Result fvm_local_cell_read(FVM_Context *context, FVM_LocalCell *cell, const FVM_Object *holder, FVM_Value *out);
FVM_Result fvm_local_cell_write(FVM_Context *context, FVM_LocalCell *cell, const FVM_Value *value);


/* [GC:] EN: Export a captured own slot and return one owned lease. Reuse an
 * existing local cell when the slot already has a local backing. When supplied,
 * publish borrows state and must succeed before a new slot binding becomes visible.
 * RU: Опубликовать собственный захваченный слот и выдать одну аренду.
 * Переиспользовать локальную ячейку, если слот уже связан с ней. Если задан
 * publish, он заимствует state и выполняется до привязки нового слота. */
FVM_Result fvm_local_ref_export(FVM_Context *context, FVM_Object *ref, FVM_LocalCell **out,
                               FVM_LocalCellPublish publish = 0, void *state = 0);


/* [GC:] EN: Borrow ref and test for an existing local lease. The caller must
 * be on the owning context thread.
 * RU: Проверить наличие локальной ячейки у ref в потоке её контекста. */
bool fvm_local_ref_shared(const FVM_Object *ref);


/* [GC:] EN: Borrow an existing native cell while this exact Ref is rooted.
 * RU: Заимствовать существующую нативную ячейку, пока Ref удерживается корнем. */
FVM_LocalCell *fvm_local_ref_backing(const FVM_Object &ref);


/* [GC:] EN: Discover ABC plans for every graph a published Ref can receive.
 * Return NOT_FOUND for an ordinary Ref or an unpublished class cell.
 * RU: Найти планы ABC для всех возможных графов опубликованной Ref.
 * Для обычной Ref либо неопубликованной ячейки вернуть NOT_FOUND. */
FVM_Result fvm_local_ref_discover_published(const FVM_Object &ref, const fvm_avm2::WorkerGraphCapture &graph);


/* [GC:] EN: Create a Ref in context that keeps its own lease on cell.
 * RU: Создать Ref в context с собственной арендой cell. */
FVM_Result fvm_local_ref_import(FVM_Context *context, FVM_LocalCell *cell, FVM_Value *out);


/* [GC:] EN: Serialize through the existing graph codec, sampling local
 * cells in ordinary slots once per graph. data_only restricts shared-cell
 * payloads to capability-free graphs. The caller owns the bytes.
 * RU: Снять граф штатным кодеком, читая локальные слоты по одному разу.
 * data_only запрещает удержание или экспорт нативных ресурсов из графа.
 * Вызывающий код владеет байтами. */
FVM_Result fvm_local_snapshot(FVM_Context *context, const FVM_Value *value,
    unsigned char **bytes, size_t *size, bool data_only, const fvm_avm2::WorkerGraphCapture *arrays = 0);


/* [GC:] EN: Inspect a rooted argument using the same local slot projection as worker serialization.
 * RU: Обойти удерживаемый аргумент с тем же представлением локальных слотов, что и при записи потоку. */
FVM_Result fvm_local_worker_probe(FVM_Context *context, const FVM_Value &value, class FVM_ExecutionWorkScope &work,
                                 const fvm_avm2::WorkerGraphCapture &graph, bool data_only = false);


#endif
