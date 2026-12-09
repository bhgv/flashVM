/* Copyright (c) 2026 bhgv
 * EN: Resolve a copied clip identity in the live display list on the owner thread.
 * RU: Найти скопированный ID клипа в живом списке показа в потоке владельца.
 */
#include "debug_clip_tree.hpp"
#include "../runtime.hpp"
#include "../../standard/movieclip_storage.hpp"
#include "../../standard/movieclip_levels.hpp"

using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
FVM_Object *FVM_DebugClipTree::resolve(FVM_Context *context, FVM_Object *root, unsigned long id) const
{
    if (!id || !contains(id))
    {
        return 0;
    }
    if (root->debug_clip_id == id)
    {
        return root;
    }
    const unsigned long parent = rows_[by_id_.find(id)->second].parent;
    FVM_Object *owner = resolve(context, root, parent);
    FVM_Object *data = 0, *children = 0;
    if (state(owner, data) == FVM_OK && private_object(data, "children", children) == FVM_OK)
    {
        for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
        {
            if (i->second.type == FVM_VALUE_OBJECT && i->second.object->debug_clip_id == id)
            {
                return i->second.object;
            }
        }
    }
    if (owner == root)
    {
        fvm_detail::vector<FVM_Object *> levels;
        fvm_movieclip_levels::snapshot(context, root, levels);
        for (size_t i = 0; i < levels.size(); ++i)
        {
            if (levels[i]->debug_clip_id == id)
            {
                return levels[i];
            }
        }
    }
    return 0;
}
