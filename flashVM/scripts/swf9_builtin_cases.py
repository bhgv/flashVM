# Copyright (c) 2026 bhgv
# EN: Map builtin and filter declarations to the fixtures that exercise their behavior.
# RU: Сопоставить объявления встроенных типов и фильтров с проверками их поведения.


# EN: Associate explicitly called methods declared in the AS3 built-in namespace.
# RU: Сопоставить вызванные методы из встроенного пространства имён AS3.
BUILTIN_METHOD_CASES = {
    "flashvm_swf9_Player9PrimitiveMembers_false": (
        ("Array", "instance", ("every", "filter", "forEach", "indexOf", "lastIndexOf", "map", "some")),
        ("Boolean", "instance", ("toString", "valueOf")),
        ("String", "instance", ("charAt", "charCodeAt", "concat", "indexOf", "lastIndexOf", "slice",
                                "substr", "substring", "toLocaleLowerCase", "toLocaleUpperCase",
                                "toLowerCase", "toString", "toUpperCase", "valueOf")),
        ("String", "static", ("fromCharCode",)),
        ("Number", "instance", ("toExponential", "toFixed", "toPrecision", "toString", "valueOf")),
        ("int", "instance", ("toExponential", "toFixed", "toPrecision", "toString", "valueOf")),
        ("uint", "instance", ("toExponential", "toFixed", "toPrecision", "toString", "valueOf")),
    ),
    "flashvm_swf9_Date": (
        ("Date", "instance", ("getDate", "getDay", "getFullYear", "getHours", "getMilliseconds", "getMinutes", "getMonth",
                              "getSeconds", "getTime", "getTimezoneOffset", "getUTCDate", "getUTCDay", "getUTCFullYear",
                              "getUTCHours", "getUTCMilliseconds", "getUTCMinutes", "getUTCMonth", "getUTCSeconds",
                              "setDate", "setFullYear", "setHours", "setMilliseconds", "setMinutes", "setMonth",
                              "setSeconds", "setTime", "setUTCDate", "setUTCFullYear", "setUTCHours", "setUTCMilliseconds",
                              "setUTCMinutes", "setUTCMonth", "setUTCSeconds", "toDateString", "toLocaleDateString",
                              "toLocaleString", "toLocaleTimeString", "toString", "toTimeString", "toUTCString",
                              "valueOf")),
    ),
    "flashvm_swf9_RegExp": (
        ("RegExp", "instance", ("exec", "test")),
        ("String", "instance", ("match", "replace", "search", "split")),
    ),
    "flashvm_swf9_ArrayMutation_false": (
        ("Array", "instance", ("concat", "join", "pop", "push", "reverse", "shift", "slice", "sort", "sortOn",
                               "splice", "unshift")),
    ),
    "flashvm_swf9_E4XNamespace_false": (
        ("XML", "instance", ("attribute", "child", "descendants", "elements", "localName", "name", "namespace")),
    ),
    "flashvm_swf9_E4XSelection_false": (
        ("XML", "instance", ("childIndex", "copy", "parent", "toString")),
        ("XMLList", "instance", ("length", "normalize", "parent", "toString")),
    ),
    "flashvm_swf9_E4XListMembers_false": (
        ("XMLList", "instance", ("addNamespace", "appendChild", "attribute", "attributes", "child", "childIndex",
                                 "children", "contains", "copy", "descendants", "elements", "hasComplexContent",
                                 "hasSimpleContent", "inScopeNamespaces", "insertChildAfter", "insertChildBefore",
                                 "localName", "name", "namespace", "namespaceDeclarations", "nodeKind",
                                 "prependChild", "removeNamespace", "replace", "setChildren", "setLocalName",
                                 "setName", "setNamespace", "text")),
    ),
    "flashvm_swf9_E4XSettings_false": (
        ("XML", "instance", ("addNamespace", "comments", "inScopeNamespaces", "namespaceDeclarations", "nodeKind",
                             "processingInstructions", "removeNamespace", "toXMLString")),
        ("XML", "static", ("defaultSettings", "setSettings", "settings")),
        ("XMLList", "instance", ("comments", "processingInstructions", "toXMLString")),
    ),
    "flashvm_swf9_E4XTreeEdit_false": (
        ("XML", "instance", ("appendChild", "children", "hasOwnProperty", "insertChildAfter", "insertChildBefore",
                             "normalize", "prependChild", "propertyIsEnumerable", "replace", "setChildren",
                             "setLocalName", "setName", "setNamespace", "text")),
        ("XMLList", "instance", ("hasOwnProperty", "propertyIsEnumerable", "valueOf")),
    ),
    "flashvm_swf9_E4XBinding_false": (
        ("Function", "instance", ("apply", "call")),
    ),
    "flashvm_swf9_PropertyEnumeration_false": (
        ("Object", "instance", ("hasOwnProperty", "propertyIsEnumerable")),
    ),
    "flashvm_swf9_PrototypeMembership_false": (
        ("Object", "instance", ("isPrototypeOf",)),
    ),
}

BUILTIN_CASES = {}  # Collected declaration keys and their registered cases.

for case, groups in BUILTIN_METHOD_CASES.items():
    for owner, side, members in groups:
        for member in members:
            BUILTIN_CASES[(owner, side, "method", member, "http://adobe.com/AS3/2006/builtin")] = case

PRIMITIVES = "flashvm_swf9_Player9PrimitiveMembers_false"  # Numeric, String, Boolean and Array traces.
for owner in ("Array", "Boolean", "Number", "Object", "String"):
    BUILTIN_CASES[(owner, "instance", "constructor", owner, "")] = PRIMITIVES
BUILTIN_CASES[("String", "instance", "get", "length", "")] = PRIMITIVES
for owner in ("Function", "Number", "String", "int", "uint"):
    BUILTIN_CASES[(owner, "static", "const", "length", "")] = PRIMITIVES
for owner in ("XML", "XMLList"):
    BUILTIN_CASES[(owner, "static", "const", "length", "")] = "flashvm_swf9_E4XListMembers_false"
for member in ("abs", "acos", "asin", "atan", "atan2", "ceil", "cos", "exp", "floor", "log",
               "max", "min", "pow", "random", "round", "sin", "sqrt", "tan"):
    BUILTIN_CASES[("Math", "static", "method", member, "")] = PRIMITIVES

GRADIENT_FIELDS = ("distance", "angle", "colors", "alphas", "ratios", "blurX", "blurY",
                   "strength", "quality", "type", "knockout")  # Same properties on the two gradient filters.
FILTER_FIELDS = {  # Both accessors are traced for each of these properties.
    "BlurFilter": ("blurX", "blurY", "quality"),
    "DropShadowFilter": ("distance", "angle", "color", "alpha", "blurX", "blurY", "strength",
                         "quality", "inner", "knockout", "hideObject"),
    "GlowFilter": ("color", "alpha", "blurX", "blurY", "strength", "quality", "inner", "knockout"),
    "BevelFilter": ("distance", "angle", "highlightColor", "highlightAlpha", "shadowColor", "shadowAlpha",
                    "blurX", "blurY", "strength", "quality", "type", "knockout"),
    "GradientGlowFilter": GRADIENT_FIELDS,
    "GradientBevelFilter": GRADIENT_FIELDS,
    "ConvolutionFilter": ("matrixX", "matrixY", "matrix", "divisor", "bias", "preserveAlpha", "clamp", "color", "alpha"),
    "ColorMatrixFilter": ("matrix",),
    "DisplacementMapFilter": ("mapBitmap", "mapPoint", "componentX", "componentY",
                              "scaleX", "scaleY", "mode", "color", "alpha"),
}
FILTERS = "flashvm_swf9_Player9FilterMembers_false"  # Computed writes, reads and clone snapshots.
BUILTIN_CASES[("flash.filters::BitmapFilter", "instance", "method", "clone", "")] = FILTERS
for name, fields in FILTER_FIELDS.items():
    owner = "flash.filters::" + name
    BUILTIN_CASES[(owner, "instance", "constructor", name, "")] = FILTERS
    BUILTIN_CASES[(owner, "instance", "method", "clone", "")] = FILTERS
    for field in fields:
        BUILTIN_CASES[(owner, "instance", "get", field, "")] = FILTERS
        BUILTIN_CASES[(owner, "instance", "set", field, "")] = FILTERS
