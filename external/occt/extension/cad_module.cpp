/* Copyright (c) 2027 bhgv
 * EN: Export geometry operations through FlashVM's stateful Lua-like ABI.
 * RU: Экспорт операций геометрии через Lua-подобный ABI FlashVM с состоянием.
 */
#include "cad_operations.hpp"

using namespace fvm_cad;

#define CAD_ENTRY(name,operation) {name,sizeof(name)-1,guarded<operation>} /* Counted export / Экспорт с длиной. */

static const FVM_NativeModuleExportV2 entries[] = {
    CAD_ENTRY("box",box), CAD_ENTRY("wire",wire), CAD_ENTRY("curve",curve),
    CAD_ENTRY("face",face), CAD_ENTRY("surface",surface), CAD_ENTRY("extrude",extrude),
    CAD_ENTRY("revolve",revolve), CAD_ENTRY("sweep",sweep), CAD_ENTRY("sweepSections",sweep_sections),
    CAD_ENTRY("loft",loft),
    CAD_ENTRY("offset",offset), CAD_ENTRY("thicken",thicken), CAD_ENTRY("fuse",fuse),
    CAD_ENTRY("cut",cut), CAD_ENTRY("common",common), CAD_ENTRY("fillet",fillet),
    CAD_ENTRY("chamfer",chamfer), CAD_ENTRY("volume",volume), CAD_ENTRY("mesh",mesh),
    CAD_ENTRY("drop",drop), CAD_ENTRY("clear",clear),
    CAD_ENTRY("faceAt",face_at), CAD_ENTRY("edgePath",edge_path), CAD_ENTRY("prismLimit",prism_limit),
    CAD_ENTRY("circle",circle), CAD_ENTRY("ellipse",ellipse), CAD_ENTRY("arc",arc),
    CAD_ENTRY("bezier",bezier), CAD_ENTRY("join",join), CAD_ENTRY("translate",translate),
    CAD_ENTRY("rotate",rotate), CAD_ENTRY("scale",scale)
}; /* Immutable list / Неизменяемый список. */

extern "C" FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV2 flashvm_native_module_v2 = {
    sizeof(FVM_NativeModuleDescriptorV2), FVM_NATIVE_MODULE_VERSION_2, FVM_ABI_VERSION,
    FVM_NATIVE_API_VERSION_3, sizeof(entries)/sizeof(entries[0]), entries,start,stop
};
