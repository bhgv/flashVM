/* Copyright (c) 2026 bhgv
 * EN: Classify built-in ABC package URIs and type spellings.
 * RU: Распознавать встроенные пакеты ABC и имена типов.
 */
#ifndef FVM_AVM2_BUILTIN_NAMES_HPP
#define FVM_AVM2_BUILTIN_NAMES_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Recognized package bits, combined for a namespace set.
 * RU: Флаги известных пакетов для объединения в наборе пространств. */
enum PackageFlag
{
    PublicPackage = 1U,    /* Empty public namespace. */
    ExtensionPackage = 2U, /* flashvm. */
    DisplayPackage = 4U,   /* flash.display. */
    EventsPackage = 8U,    /* flash.events. */
    NetPackage = 16U,      /* flash.net. */
    ErrorsPackage = 32U,   /* flash.errors. */
    AS3Package = 64U,      /* Exact AS3 builtin namespace URI. */
    UtilsPackage = 128U,    /* flash.utils. */
    ByteArrayInterface = 256U, /* flash.utils:IDataInput or flash.utils:IDataOutput. */
    GeomPackage = 512U,    /* flash.geom. */
    TextPackage = 1024U,   /* flash.text. */
    FiltersPackage = 2048U, /* flash.filters. */
    SystemPackage = 4096U, /* flash.system. */
    UiPackage = 8192U, /* flash.ui. */
    XmlPackage = 16384U, /* flash.xml. */
    AccessibilityPackage = 32768U, /* flash.accessibility. */
    MediaPackage = 65536U, /* flash.media. */
    PrintingPackage = 131072U, /* flash.printing. */
    DispatcherInterface = 262144U, /* flash.events:IEventDispatcher. */
    SamplerPackage = 524288U, /* flash.sampler. */
    ExternalPackage = 1048576U, /* flash.external. */
    ProfilerPackage = 2097152U, /* flash.profiler. */
    DebuggerPackage = 4194304U, /* flash.debugger. */
    TracePackage = 8388608U, /* flash.trace. */
    AdobeUtilsPackage = 16777216U, /* adobe.utils. */
    VectorPackage = 33554432U, /* __AS3__.vec. */
    TextEnginePackage = 67108864U, /* flash.text.engine. */
    Display3DPackage = 134217728U, /* flash.display3D. */
    TexturesPackage = 268435456U, /* flash.display3D.textures. */
    ConcurrentPackage = 536870912U, /* flash.concurrent. */
    PermissionsPackage = 1073741824U /* flash.permissions. */
};


/* EN: Read the built-in package flag for the given encoded kind and counted URI.
 * RU: Определить флаг встроенного пакета по виду и URI с известной длиной. */
unsigned int package_flags(unsigned int kind, const FVM_Value &uri);


/* EN: Classify a counted name in the approved packages and update its type and token.
 * RU: Распознать имя в заданных пакетах и сохранить его тип и маркер. */
void builtins(const FVM_Value &text, unsigned int packages, Name &out);
}
#endif
