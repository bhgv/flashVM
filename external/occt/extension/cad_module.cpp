/* Copyright (c) 2027 bhgv
 * EN: Export geometry operations through FlashVM's stateful Lua-like ABI.
 * RU: Экспорт операций геометрии через Lua-подобный ABI FlashVM с состоянием.
 */
#include "cad_operations.hpp"

using namespace fvm_cad;

#define CAD_ENTRY(name,operation) {name,sizeof(name)-1,guarded<operation>} /* Counted export / Экспорт с длиной. */

static const FVM_NativeModuleExportV2 entries[] = {
    CAD_ENTRY("cadBox",box), CAD_ENTRY("cadWire",wire), CAD_ENTRY("cadCurve",curve),
    CAD_ENTRY("cadFace",face), CAD_ENTRY("cadSurface",surface), CAD_ENTRY("cadExtrude",extrude),
    CAD_ENTRY("cadRevolve",revolve), CAD_ENTRY("cadSweep",sweep), CAD_ENTRY("cadLoft",loft),
    CAD_ENTRY("cadOffset",offset), CAD_ENTRY("cadThicken",thicken), CAD_ENTRY("cadFuse",fuse),
    CAD_ENTRY("cadCut",cut), CAD_ENTRY("cadCommon",common), CAD_ENTRY("cadFillet",fillet),
    CAD_ENTRY("cadChamfer",chamfer), CAD_ENTRY("cadVolume",volume), CAD_ENTRY("cadMesh",mesh),
    CAD_ENTRY("cadDrop",drop), CAD_ENTRY("cadClear",clear),
    CAD_ENTRY("cadFaceAt",face_at), CAD_ENTRY("cadPrismLimit",prism_limit),
    CAD_ENTRY("cadCircle",circle), CAD_ENTRY("cadEllipse",ellipse), CAD_ENTRY("cadArc",arc),
    CAD_ENTRY("cadBezier",bezier), CAD_ENTRY("cadJoin",join), CAD_ENTRY("cadTranslate",translate),
    CAD_ENTRY("cadRotate",rotate), CAD_ENTRY("cadScale",scale)
}; /* Immutable list / Неизменяемый список. */

extern "C" FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV2 flashvm_native_module_v2 = {
    sizeof(FVM_NativeModuleDescriptorV2), FVM_NATIVE_MODULE_VERSION_2, FVM_ABI_VERSION,
    FVM_NATIVE_API_VERSION_3, sizeof(entries)/sizeof(entries[0]), entries,start,stop
};
