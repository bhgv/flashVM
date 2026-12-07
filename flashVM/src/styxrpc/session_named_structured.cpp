/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture live own slots alongside one detached named-channel graph.
 * RU: Захватывать живые собственные слоты рядом с одним снимком именованного графа.
 */
#include "session_named_values.hpp"
#include "session_named_member_data.hpp"
#include "session_named_members.hpp"
#include "session_named_snapshot.hpp"
#include "../capi/table_index_binding.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/property_key.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/serialization.h"
#include <cstdlib>
#include <cstring>
#include <new>

namespace
{
struct Link
{
    const FVM_Object *object; /* Own-data container, held by the source graph. */
    size_t parent;            /* Preceding container index; zero at the root. */
    size_t depth;             /* Number of selectors from the root. */
    FVM_NamedMemberKey key;   /* Last selector on the shortest known path. */
};

struct Binding
{
    const FVM_Object *ref;          /* [GC:] Operand held by its own slot in the source. */
    const FVM_AccessorEntry *entry; /* Exact slot masked in the copied graph. */
    size_t parent;         /* Index of the container whose slot binds ref. */
    FVM_NamedMemberKey key; /* Terminal own slot name or numeric index. */
};

struct Tree
{
    fvm_detail::vector<Link> nodes;     /* Parent-linked breadth-first queue. */
    fvm_detail::vector<Binding> slots;  /* One entry per explicit live slot. */
    fvm_detail::map<uintptr_t, bool> seen; /* Aliases and cycles use one visited node. */
};

struct Bytes
{
    unsigned char *data; /* malloc-owned wire buffer, or NULL. */
    size_t size;         /* Initialized byte count. */


    /* EN: Start without an encoded field. / RU: Начать без закодированного поля. */
    Bytes() : data(NULL), size(0) {}


    /* EN: Drop the buffer on success or failure. / RU: Освободить буфер при любом исходе. */
    ~Bytes() { free(data); }
};


/* EN: Walk only own-data container kinds. Graph snapshots may contain other leaf values.
 * RU: Обходить контейнеры собственных данных. Снимок может содержать другие листья. */
bool container(const FVM_Object &object)
{
    return !object.metatable &&
        (object.resource_kind == FVM_RESOURCE_PLAIN_OBJECT ||
         object.resource_kind == FVM_RESOURCE_ARRAY || object.resource_kind == FVM_RESOURCE_OBJECT);
}


/* EN: Queue an unseen container referenced by its parent's own slot key.
 * RU: Поставить ещё не посещённый контейнер по ключу собственного слота родителя. */
void add_child(Tree &tree, size_t parent, const FVM_NamedMemberKey &key, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || !container(*value.object) || tree.seen.find(reinterpret_cast<uintptr_t>(value.object)) != tree.seen.end())
    {
        return;
    }
    const Link link = {value.object, parent, tree.nodes[parent].depth + 1, key};
    tree.seen[reinterpret_cast<uintptr_t>(value.object)] = true;
    tree.nodes.push_back(link);
}


/* EN: Remember a ref slot if it fits in one structured message.
 * RU: Запомнить ссылочный слот, если он помещается в структурированное сообщение. */
bool add_binding(Tree &tree, size_t parent, const FVM_NamedMemberKey &key, const FVM_AccessorEntry &access)
{
    const FVM_Object *ref = fvm_variable_ref_accessor(access);
    if (!ref)
    {
        return true;
    }
    if (tree.nodes[parent].depth >= STYXRPC_CELL_PATH_KEYS || tree.slots.size() >= STYXRPC_NAMED_ATTACHMENTS)
    {
        return false;
    }
    const Binding entry = {ref, &access, parent, key};
    tree.slots.push_back(entry);
    return true;
}


/* EN: Collect own names and numeric entries from this node without running getters.
 * RU: Собрать собственные имена и числовые записи узла без вызова getter. */
bool visit(Tree &tree, size_t id)
{
    const FVM_Object &object = *tree.nodes[id].object;
    typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties;
    typedef fvm_detail::map<unsigned long, FVM_Value> Indices;
    typedef fvm_detail::map<fvm_detail::string, FVM_AccessorEntry> Accessors;
    FVM_NamedMemberKey key;
    key.kind = STYXRPC_CELL_PATH_NAME;
    for (Properties::const_iterator it = object.properties.begin(); it != object.properties.end(); ++it)
    {
        key.name = it->first;
        add_child(tree, id, key, it->second);
    }
    for (Accessors::const_iterator it = object.accessors.begin(); it != object.accessors.end(); ++it)
    {
        key.kind = STYXRPC_CELL_PATH_NAME;
        key.name = it->first;
        unsigned long index;
        if (object.resource_kind != FVM_RESOURCE_PLAIN_OBJECT && fvm_property_terminated(key.name) &&
            fvm_as_index(key.name.c_str(), &index))
        {
            key.kind = STYXRPC_CELL_PATH_INDEX;
            key.index = static_cast<uint32_t>(index);
        }
        if (!add_binding(tree, id, key, it->second))
        {
            return false;
        }
    }
    key.kind = STYXRPC_CELL_PATH_INDEX;
    for (Indices::const_iterator it = object.indexed.begin(); it != object.indexed.end(); ++it)
    {
        key.index = static_cast<uint32_t>(it->first);
        const FVM_Object *holder = fvm_table_index_binding(it->second);
        if (!holder)
        {
            add_child(tree, id, key, it->second);
            continue;
        }
        Accessors::const_iterator entry = holder->accessors.find(FVM_TABLE_INDEX_VALUE);
        if (entry == holder->accessors.end() || !add_binding(tree, id, key, entry->second))
        {
            return false;
        }
    }
    return true;
}


/* EN: Encode a slot's non-owning selector record, reserving the zero token.
 * RU: Закодировать путь слота без аренды с зарезервированным нулевым жетоном. */
FVM_Result encode_path(const Tree &tree, const Binding &binding, Bytes &out)
{
    static const unsigned char zero[STYXRPC_CELL_TOKEN] = {0}; /* A selector grants no live lease. */
    const size_t count = tree.nodes[binding.parent].depth + 1;
    StyxRpcCellPathKey parts[STYXRPC_CELL_PATH_KEYS];
    parts[count - 1] = fvm_named_member_wire_key(binding.key);
    size_t id = binding.parent;
    for (size_t index = count - 1; index; --index)
    {
        parts[index - 1] = fvm_named_member_wire_key(tree.nodes[id].key);
        id = tree.nodes[id].parent;
    }
    return fvm_named_path_frame(zero, parts, count, &out.data, &out.size);
}


/* [GC:] EN: Snapshot value, then encode only the explicitly captured operands in tree.
 * RU: Сделать снимок value, затем закодировать только явно захваченные операнды tree. */
FVM_Result encode(FVM_Context *context, const FVM_NamedRoute &route, const FVM_Value *value,
    const Tree &tree, unsigned char **out, size_t *size)
{
    unsigned char *graph;
    size_t length;
    const size_t count = tree.slots.size();
    const FVM_AccessorEntry *masked[STYXRPC_NAMED_ATTACHMENTS];
    for (size_t i = 0; i < count; ++i)
    {
        masked[i] = tree.slots[i].entry;
    }
    FVM_Result status = fvm_named_snapshot_skeleton(context, value, masked, count, &graph, &length);
    if (status != FVM_OK)
    {
        return status;
    }
    Bytes snapshot;
    if (length < STYXRPC_NAMED_RECORD_MAX)
    {
        snapshot.size = length + 1;
        snapshot.data = static_cast<unsigned char *>(malloc(snapshot.size));
        if (snapshot.data)
        {
            snapshot.data[0] = STYXRPC_NAMED_VALUE;
            std::memcpy(snapshot.data + 1, graph, length);
        }
    }
    fvm_serialized_free(graph);
    if (!snapshot.data)
    {
        return length < STYXRPC_NAMED_RECORD_MAX ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    }
    Bytes paths[STYXRPC_NAMED_ATTACHMENTS];
    Bytes refs[STYXRPC_NAMED_ATTACHMENTS];
    StyxRpcNamedAttachment attachments[STYXRPC_NAMED_ATTACHMENTS];
    for (size_t i = 0; i < count; ++i)
    {
        status = encode_path(tree, tree.slots[i], paths[i]);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Value ref;
        fvm_value_undefined(&ref);
        ref.type = FVM_VALUE_OBJECT;
        ref.object = const_cast<FVM_Object *>(tree.slots[i].ref);
        status = fvm_named_encode(context, route, &ref, &refs[i].data, &refs[i].size);
        if (status != FVM_OK)
        {
            return status;
        }
        attachments[i].path.bytes = paths[i].data;
        attachments[i].path.size = paths[i].size;
        attachments[i].reference.bytes = refs[i].data;
        attachments[i].reference.size = refs[i].size;
    }
    const StyxRpcNamedField copied = {snapshot.data, snapshot.size};
    if (!styxrpc_named_structured_write(&copied, attachments, count, NULL, 0, &length))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *frame = static_cast<unsigned char *>(malloc(length));
    if (!frame)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!styxrpc_named_structured_write(&copied, attachments, count, frame, length, size))
    {
        free(frame);
        return FVM_INVALID_ARGUMENT;
    }
    *out = frame;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See session_named_values.hpp. / См. session_named_values.hpp. */
FVM_Result fvm_named_encode_structured(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, bool allow_vector, unsigned char **out, size_t *size)
{
    if (value->type != FVM_VALUE_OBJECT || !value->object || !container(*value->object))
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        Tree tree;
        const Link root = {value->object, 0, 0, FVM_NamedMemberKey()};
        tree.nodes.push_back(root);
        tree.seen[reinterpret_cast<uintptr_t>(value->object)] = true;
        for (size_t id = 0; id < tree.nodes.size(); ++id)
        {
            if (!visit(tree, id))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (tree.slots.empty())
        {
            return FVM_NOT_FOUND;
        }
        if (allow_vector)
        {
            bool all_root = true;
            for (size_t i = 0; i < tree.slots.size(); ++i)
            {
                all_root &= tree.slots[i].parent == 0;
            }
            if (all_root)
            {
                return FVM_NOT_FOUND;
            }
        }
        return encode(context, route, value, tree, out, size);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
