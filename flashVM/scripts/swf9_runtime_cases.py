# Copyright (c) 2026 bhgv
# EN: Associate checked runtime results with their exact Player 9 declarations.
# RU: Сопоставить проверенные результаты выполнения с точными объявлениями Player 9.
from pathlib import Path


AS3 = "http://adobe.com/AS3/2006/builtin"  # Namespace used by native primitive methods.
VALUES = "flashvm_swf9_Player9ValueMembers_false"  # Value and constructor fixture in both Flex variants.

GROUPS = {  # Fixture names and the members whose behavior is checked.
    VALUES: (
        ("Error", "instance", "slot", ("name", "message")),
        ("Error", "instance", "method", ("getStackTrace",)),
        ("Number", "static", "const", ("MIN_VALUE", "MAX_VALUE", "NaN", "POSITIVE_INFINITY", "NEGATIVE_INFINITY")),
        ("int", "static", "const", ("MIN_VALUE", "MAX_VALUE")),
        ("uint", "static", "const", ("MIN_VALUE", "MAX_VALUE")),
        ("int", "instance", "constructor", ("int",)),
        ("uint", "instance", "constructor", ("uint",)),
        ("Array", "static", "const", ("CASEINSENSITIVE", "NUMERIC", "RETURNINDEXEDARRAY", "UNIQUESORT")),
        ("Function", "instance", "get", ("length",)),
    ),
    "flashvm_swf9_Player9SceneMembers_false": (
        ("flash.display::DisplayObject", "instance", "method", ("getRect",)),
        ("flash.display::DisplayObject", "instance", "set", ("alpha", "rotation")),
        ("flash.display::Sprite", "instance", "get", ("buttonMode", "graphics", "hitArea")),
        ("flash.display::Sprite", "instance", "set", ("hitArea",)),
        ("flash.display::InteractiveObject", "instance", "get", ("focusRect", "mouseEnabled")),
        ("flash.display::InteractiveObject", "instance", "set", ("focusRect", "mouseEnabled")),
        ("flash.display::DisplayObjectContainer", "instance", "get", ("mouseChildren",)),
        ("flash.display::DisplayObjectContainer", "instance", "set", ("mouseChildren",)),
        ("flash.display::Loader", "instance", "constructor", ("Loader",)),
        ("flash.display::Loader", "instance", "method", ("addChild", "addChildAt", "removeChild",
                                                       "removeChildAt", "setChildIndex")),
        ("flash.display::Bitmap", "instance", "set", ("pixelSnapping",)),
        ("flash.display::BitmapData", "instance", "get", ("height",)),
    ),
    "flashvm_swf9_Player9Files_false": (
        ("flash.net::FileReference", "instance", "constructor", ("FileReference",)),
        ("flash.net::FileReference", "instance", "method", ("browse", "cancel", "download", "upload")),
        ("flash.net::FileReference", "instance", "get", ("creationDate", "modificationDate", "creator",
                                                        "name", "size", "type")),
        ("flash.net::FileReferenceList", "instance", "constructor", ("FileReferenceList",)),
        ("flash.net::FileReferenceList", "instance", "method", ("browse",)),
    ),
    "flashvm_swf9_Player9Library_false": (
        ("flash.accessibility::AccessibilityProperties", "instance", "slot",
         ("description", "forceSimple", "noAutoLabeling", "shortcut")),
        ("flash.media::ID3Info", "instance", "slot", ("comment", "genre", "songName", "track", "year")),
        ("flash.media::SoundTransform", "instance", "get", ("rightToLeft",)),
        ("flash.media::SoundTransform", "instance", "set", ("leftToLeft", "rightToLeft", "rightToRight", "volume")),
        ("flash.text::TextExtent", "instance", "slot", ("ascent", "height", "textFieldWidth")),
        ("flash.net::FileFilter", "instance", "get", ("description",)),
        ("flash.net::FileFilter", "instance", "set", ("description", "extension", "macType")),
        ("flash.ui::ContextMenuBuiltInItems", "instance", "slot", ("forwardAndBack", "loop", "play",
                                                                "quality", "rewind", "save")),
        ("flash.ui::ContextMenuItem", "instance", "set", ("enabled", "separatorBefore", "visible")),
        ("flash.events::ErrorEvent", "instance", "constructor", ("ErrorEvent",)),
        ("flash.events::SecurityErrorEvent", "instance", "constructor", ("SecurityErrorEvent",)),
        ("flash.events::ContextMenuEvent", "instance", "set", ("mouseTarget",)),
        ("flash.events::NetStatusEvent", "instance", "set", ("info",)),
        ("flash.events::SyncEvent", "instance", "set", ("changeList",)),
    ),
    "flashvm_swf9_Player9Host_false": (
        ("flash.accessibility::Accessibility", "static", "method", ("sendEvent", "updateProperties")),
        ("flash.system::SecurityDomain", "static", "get", ("currentDomain",)),
        ("flash.system::System", "static", "get", ("useCodePage", "totalMemory", "vmVersion")),
        ("flash.system::System", "static", "set", ("useCodePage",)),
        ("flash.accessibility::Accessibility", "static", "get", ("active",)),
        ("flash.display::InteractiveObject", "instance", "get", ("contextMenu",)),
        ("flash.display::InteractiveObject", "instance", "set", ("contextMenu",)),
        ("flash.ui::ContextMenu", "instance", "constructor", ("ContextMenu",)),
        ("flash.ui::ContextMenu", "instance", "get", ("builtInItems", "customItems")),
        ("flash.ui::ContextMenu", "instance", "set", ("builtInItems", "customItems")),
        ("flash.ui::ContextMenu", "instance", "method", ("clone", "hideBuiltInItems")),
        ("flash.ui::ContextMenuItem", "instance", "set", ("caption",)),
        ("flash.sampler::StackFrame", "instance", "method", ("toString",)),
        ("flash.sampler::StackFrame", "instance", "const", ("name", "file", "line")),
        ("flash.sampler::Sample", "instance", "const", ("stack", "time")),
        ("flash.sampler::NewObjectSample", "instance", "const", ("id", "type")),
        ("flash.sampler::NewObjectSample", "instance", "get", ("object",)),
        ("flash.sampler::DeleteObjectSample", "instance", "const", ("id", "size")),
    ),
    "flashvm_swf9_Player9SystemCommands_false": (
        ("flash.system::System", "static", "method", ("exit", "pause", "resume", "setClipboard")),
        ("flash.system::Security", "static", "method", ("showSettings",)),
    ),
    "flashvm_swf9_Player9Capabilities_false": (
        ("flash.ui::Keyboard", "static", "get", ("capsLock", "numLock")),
        ("flash.ui::Keyboard", "static", "method", ("isAccessible",)),
    ),
    "flashvm_swf9_Player9Services_false": (
        ("flash.display::AVM1Movie", "instance", "method", ("addCallback", "call")),
        ("flash.net::NetConnection", "instance", "constructor", ("NetConnection",)),
        ("flash.net::NetConnection", "instance", "get", ("uri",)),
        ("flash.net::NetConnection", "instance", "method", ("connect", "close")),
        ("flash.net::NetStream", "instance", "constructor", ("NetStream",)),
        ("flash.net::XMLSocket", "instance", "constructor", ("XMLSocket",)),
        ("flash.net::Responder", "instance", "constructor", ("Responder",)),
        ("flash.system::Security", "static", "get", ("sandboxType",)),
        ("flash.system::IME", "static", "get", ("enabled",)),
        ("flash.accessibility::AccessibilityImplementation", "instance", "constructor",
         ("AccessibilityImplementation",)),
        ("flash.accessibility::AccessibilityImplementation", "instance", "slot", ("errno", "stub")),
        ("flash.accessibility::AccessibilityImplementation", "instance", "method",
         ("accDoDefaultAction", "accLocation", "accSelect", "getChildIDArray", "get_accDefaultAction",
          "get_accFocus", "get_accName", "get_accRole", "get_accSelection", "get_accState", "get_accValue", "isLabeledBy")),
        ("flash.trace::Trace", "static", "method", ("getLevel", "getListener", "setLevel", "setListener")),
    ),
    "flashvm_swf9_Input": (
        ("flash.events::MouseEvent", "instance", "method", ("updateAfterEvent",)),
        ("flash.events::MouseEvent", "instance", "set", ("relatedObject",)),
        ("flash.events::KeyboardEvent", "instance", "method", ("updateAfterEvent",)),
        ("flash.display::DisplayObject", "instance", "get", ("mask", "mouseX")),
        ("flash.display::DisplayObject", "instance", "set", ("mask",)),
        ("flash.display::InteractiveObject", "instance", "get", ("doubleClickEnabled",)),
        ("flash.display::InteractiveObject", "instance", "set", ("doubleClickEnabled",)),
    ),
    "flashvm_swf9_TabImage_false": (
        ("flash.display::DisplayObjectContainer", "instance", "get", ("tabChildren",)),
        ("flash.display::DisplayObjectContainer", "instance", "set", ("tabChildren",)),
        ("flash.display::InteractiveObject", "instance", "get", ("tabEnabled", "tabIndex")),
        ("flash.display::InteractiveObject", "instance", "set", ("tabEnabled", "tabIndex")),
        ("flash.display::MovieClip", "instance", "get", ("enabled",)),
        ("flash.display::MovieClip", "instance", "set", ("enabled",)),
        ("flash.display::Stage", "instance", "set", ("tabChildren",)),
    ),
    "flashvm_swf9_ScaleGrid_false": (
        ("flash.display::DisplayObject", "instance", "get", ("scale9Grid",)),
        ("flash.display::DisplayObject", "instance", "set", ("scale9Grid",)),
    ),
    "flashvm_swf9_Timeline": (
        ("flash.display::MovieClip", "instance", "method", ("gotoAndPlay", "nextFrame", "prevFrame")),
    ),
    "flashvm_swf9_Player9ButtonMenu_false": (
        ("flash.display::MovieClip", "instance", "get", ("trackAsMenu",)),
        ("flash.display::MovieClip", "instance", "set", ("trackAsMenu",)),
    ),
    "flashvm_swf9_SpriteDrag": (
        ("flash.display::Sprite", "instance", "method", ("startDrag", "stopDrag")),
        ("flash.display::Sprite", "instance", "get", ("dropTarget",)),
    ),
    "flashvm_swf9_Palette_false": (
        ("flash.display::BitmapData", "instance", "method", ("paletteMap",)),
    ),
    "flashvm_swf9_Player9MovieSecurity_false": (
        ("flash.system::Security", "static", "method", ("allowDomain", "allowInsecureDomain")),
        ("flash.system::Security", "static", "get", ("exactSettings",)),
        ("flash.system::Security", "static", "set", ("exactSettings",)),
        ("flash.system::Capabilities", "static", "get", ("_internal",)),
        ("flash.system::System", "static", "get", ("ime",)),
    ),
    "flashvm_swf9_Player9MarkupImages_false": (
        ("flash.text::TextField", "instance", "method", ("getImageReference",)),
    ),
    "flashvm_swf9_Player9SnapshotColor_false": (
        ("flash.text::TextSnapshot", "instance", "method", ("setSelectColor",)),
    ),
}

RUNTIME_CASES = {}  # Exact keys merged into the SDK member catalogue.
for case, groups in GROUPS.items():
    for owner, side, kind, members in groups:
        for member in members:
            RUNTIME_CASES[(owner, side, kind, member, "")] = case

# EN: Derive constructor keys from the exact type names checked by the value fixture.
# RU: Получить ключи конструкторов из имён типов, проверяемых фильмом значений.
trace = Path(__file__).resolve().parents[1] / "tests/fixtures/avm2/demo/player9-value-members.txt"
for line in trace.read_text(encoding="utf-8").splitlines():
    if line.startswith("error "):
        _, owner, message, identifier = line.split()
        if (message, identifier) != ("expected", "41"):
            raise ValueError(f"Invalid error constructor expectation: {line}")
        RUNTIME_CASES[(owner, "instance", "constructor", owner.split("::")[-1], "")] = VALUES

for owner in ("Namespace", "QName", "XML"):
    member = "length" if owner == "XML" else "toString"
    for name in (member, "valueOf"):
        RUNTIME_CASES[(owner, "instance", "method", name, AS3)] = VALUES
RUNTIME_CASES[("String", "instance", "method", "localeCompare", AS3)] = "flashvm_swf9_Player9PrimitiveMembers_false"
for name in ("attributes", "contains", "hasComplexContent", "hasSimpleContent"):
    RUNTIME_CASES[("XML", "instance", "method", name, AS3)] = "flashvm_swf9_Xml"
for name in ("notification", "setNotification"):
    RUNTIME_CASES[("XML", "instance", "method", name, AS3)] = "flashvm_swf9_E4XTreeEdit_false"
for name in ("getErrorMessage", "throwError"):
    RUNTIME_CASES[("Error", "static", "method", name, "")] = "flashvm_swf9_Player9PrimitiveMembers_false"
for name in ("getTextRunInfo", "hitTestTextNearPos"):
    RUNTIME_CASES[("flash.text::TextSnapshot", "instance", "method", name, "")] = "flashvm_swf9_Player9MediaAMF-text_false"

for event in ("TextEvent", "ErrorEvent", "IOErrorEvent", "SecurityErrorEvent", "ContextMenuEvent", "NetStatusEvent",
              "SyncEvent", "DataEvent", "IMEEvent", "AsyncErrorEvent"):
    RUNTIME_CASES[(f"flash.events::{event}", "instance", "method", "toString", "")] = "flashvm_swf9_Player9Library_false"
for event in ("TextEvent", "ErrorEvent", "IOErrorEvent", "SecurityErrorEvent"):
    RUNTIME_CASES[(f"flash.events::{event}", "instance", "method", "clone", "")] = "flashvm_swf9_Player9Library_false"

for owner, namespace, methods in (
    ("flash.net::IDynamicPropertyOutput", "flash.net:IDynamicPropertyOutput", ("writeDynamicProperty",)),
    ("flash.net::IDynamicPropertyWriter", "flash.net:IDynamicPropertyWriter", ("writeDynamicProperties",)),
    ("flash.utils::IExternalizable", "flash.utils:IExternalizable", ("readExternal", "writeExternal")),
):
    for name in methods:
        RUNTIME_CASES[(owner, "instance", "method", name, namespace)] = "flashvm_swf9_Player9MediaAMF-text_false"


# EN: Associate new declarations with cases that exercise data, state or errors on the owner.
# RU: Связать новые объявления с проверками данных, состояния или ошибок у владельца.
OWNER_CASES = {
    "DisplayContract": (
        ("flash.display::AVM1Movie", "instance", "constructor", ("AVM1Movie",)),
        ("flash.display::MorphShape", "instance", "constructor", ("MorphShape",)),
        ("flash.display::BitmapData", "instance", "method", ("perlinNoise",)),
        ("flash.display::DisplayObject", "instance", "constructor", ("DisplayObject",)),
        ("flash.display::DisplayObject", "instance", "get", ("accessibilityProperties", "mouseY")),
        ("flash.display::DisplayObject", "instance", "set", ("accessibilityProperties",)),
        ("flash.display::InteractiveObject", "instance", "constructor", ("InteractiveObject",)),
        ("flash.display::InteractiveObject", "instance", "get", ("accessibilityImplementation",)),
        ("flash.display::InteractiveObject", "instance", "set", ("accessibilityImplementation",)),
        ("flash.display::DisplayObjectContainer", "instance", "constructor", ("DisplayObjectContainer",)),
        ("flash.display::DisplayObjectContainer", "instance", "method", ("getObjectsUnderPoint",)),
        ("flash.display::Graphics", "instance", "constructor", ("Graphics",)),
        ("flash.display::Stage", "instance", "constructor", ("Stage",)),
        ("flash.display::Stage", "instance", "get", ("stageFocusRect",)),
        ("flash.display::Stage", "instance", "set", ("stageFocusRect",)),
        ("flash.display::Scene", "instance", "constructor", ("Scene",)),
        ("flash.display::LoaderInfo", "instance", "constructor", ("LoaderInfo",)),
        ("flash.display::LoaderInfo", "instance", "get", ("sharedEvents", "sameDomain", "childAllowsParent",
                                                          "parentAllowsChild")),
        ("flash.display::LoaderInfo", "instance", "method", ("dispatchEvent",)),
        ("flash.display::LoaderInfo", "static", "method", ("getLoaderInfoByDefinition",)),
    ),
    "ForeignHits": (
        ("flash.display::DisplayObjectContainer", "instance", "method", ("areInaccessibleObjectsUnderPoint",)),
        ("flash.display::Stage", "instance", "method", ("isFocusInaccessible",)),
    ),
    "BitmapLock": (
        ("flash.display::BitmapData", "instance", "method", ("lock", "unlock")),
    ),
    "Local": (
        ("flash.display::LoaderInfo", "instance", "get", ("parameters",)),
        ("flash.net::LocalConnection", "instance", "constructor", ("LocalConnection",)),
        ("flash.net::LocalConnection", "instance", "get", ("client",)),
        ("flash.net::LocalConnection", "instance", "set", ("client",)),
        ("flash.net::LocalConnection", "instance", "method", ("allowDomain", "allowInsecureDomain",
                                                           "close", "connect", "send")),
    ),
    "XMLSocket": (
        ("flash.net::XMLSocket", "instance", "get", ("connected",)),
        ("flash.net::XMLSocket", "instance", "method", ("close", "connect", "send")),
    ),
    "Remoting": (
        ("flash.net::NetConnection", "instance", "method", ("addHeader", "call")),
        ("flash.net::NetConnection", "instance", "get", ("client", "connectedProxyType", "objectEncoding",
                                                        "proxyType", "usingTLS")),
        ("flash.net::NetConnection", "instance", "set", ("client", "objectEncoding", "proxyType")),
        ("flash.net::NetConnection", "static", "get", ("defaultObjectEncoding",)),
        ("flash.net::NetConnection", "static", "set", ("defaultObjectEncoding",)),
        ("flash.net::NetStream", "instance", "get", ("objectEncoding",)),
        ("flash.net::SharedObject", "instance", "constructor", ("SharedObject",)),
    ),
    "Stream": (
        ("flash.net::NetStream", "instance", "get", ("bufferLength", "bytesLoaded", "bytesTotal", "client", "videoCodec")),
        ("flash.net::NetStream", "instance", "set", ("client",)),
        ("flash.net::NetStream", "instance", "method", ("pause", "play", "resume", "seek", "togglePause")),
        ("flash.media::Video", "instance", "method", ("attachNetStream",)),
    ),
    "VideoPolicy": (
        ("flash.net::NetStream", "instance", "get", ("checkPolicyFile",)),
        ("flash.net::NetStream", "instance", "set", ("checkPolicyFile",)),
    ),
    "StreamTracks": (
        ("flash.net::NetStream", "instance", "get", ("audioCodec", "currentFPS", "decodedFrames", "soundTransform")),
        ("flash.net::NetStream", "instance", "set", ("soundTransform",)),
        ("flash.net::NetStream", "instance", "method", ("receiveAudio", "receiveVideo", "receiveVideoFPS")),
    ),
    "Devices": (
        ("flash.media::Camera", "static", "method", ("getCamera",)),
        ("flash.media::Camera", "instance", "get", ("activityLevel", "currentFPS", "fps", "height", "index", "motionLevel",
                                                   "motionTimeout", "muted", "name", "width")),
        ("flash.media::Camera", "instance", "method", ("setCursor", "setMode", "setMotionLevel")),
        ("flash.media::Microphone", "static", "method", ("getMicrophone",)),
        ("flash.media::Microphone", "instance", "get", ("gain", "index", "name", "rate", "silenceLevel", "silenceTimeout",
                                                       "useEchoSuppression")),
        ("flash.media::Microphone", "instance", "set", ("gain", "rate")),
        ("flash.media::Microphone", "instance", "method", ("setSilenceLevel", "setUseEchoSuppression")),
        ("flash.media::Video", "instance", "method", ("attachCamera", "clear")),
        ("flash.ui::Mouse", "static", "method", ("hide", "show")),
    ),
    "SharedObject": (
        ("flash.net::SharedObject", "static", "method", ("deleteAll", "getDiskUsage")),
    ),
    "RemoteShared": (
        ("flash.net::SharedObject", "static", "method", ("getRemote",)),
        ("flash.net::SharedObject", "instance", "method", ("close", "connect", "send", "setDirty")),
        ("flash.net::SharedObject", "instance", "set", ("fps",)),
    ),
    "Publication": (
        ("flash.media::Camera", "instance", "get", ("bandwidth", "keyFrameInterval", "loopback", "quality")),
        ("flash.media::Camera", "instance", "method", ("setKeyFrameInterval", "setLoopback", "setQuality")),
        ("flash.net::NetStream", "instance", "get", ("liveDelay",)),
        ("flash.net::NetStream", "instance", "method", ("attachAudio", "attachCamera", "close", "publish", "send")),
        ("flash.media::Microphone", "instance", "get", ("activityLevel", "muted", "soundTransform")),
        ("flash.media::Microphone", "instance", "set", ("soundTransform",)),
        ("flash.media::Microphone", "instance", "method", ("setLoopBack",)),
    ),
    "FontLibrary": (
        ("flash.text::TextField", "instance", "set", ("embedFonts",)),
        ("flash.text::Font", "instance", "get", ("fontName", "fontStyle", "fontType")),
        ("flash.text::Font", "instance", "method", ("hasGlyphs",)),
        ("flash.text::Font", "static", "method", ("enumerateFonts", "registerFont")),
    ),
    "TextOptions": (
        ("flash.text::TextField", "instance", "get", ("antiAliasType", "gridFitType", "sharpness", "thickness",
                                                      "styleSheet", "useRichTextClipboard")),
        ("flash.text::TextField", "instance", "set", ("antiAliasType", "gridFitType", "sharpness", "thickness",
                                                      "styleSheet", "useRichTextClipboard")),
        ("flash.text::TextField", "instance", "method", ("getRawText", "getTextRuns", "getXMLText", "insertXMLText")),
    ),
    "HostPolicy": (
        ("flash.external::ExternalInterface", "static", "get", ("objectID",)),
        ("flash.external::ExternalInterface", "static", "method", ("addCallback", "call")),
        ("flash.external::ExternalInterface", "static", "slot", ("marshallExceptions",)),
        ("flash.system::IME", "static", "get", ("conversionMode",)),
        ("flash.system::IME", "static", "set", ("constructOK", "conversionMode", "enabled")),
        ("flash.system::IME", "static", "method", ("doConversion", "setCompositionString")),
        ("flash.system::Security", "static", "get", ("disableAVM1Loading",)),
        ("flash.system::Security", "static", "set", ("disableAVM1Loading",)),
        ("flash.system::Security", "static", "method", ("loadPolicyFile",)),
    ),
    "Constructors": tuple(
        (name, "instance", "constructor", (name.rsplit("::", 1)[-1],))
        for name in (
            "flash.system::Security", "flash.system::IME",
            "flash.text::Font", "flash.system::System",
            "flash.external::ExternalInterface", "flash.text::TextSnapshot",
            "flash.accessibility::Accessibility", "Class", "Function",
            "flash.system::Capabilities", "Math",
            "adobe.utils::CustomActions", "adobe.utils::XMLUI",
            "flash.events::EventPhase", "flash.events::TextEvent",
            "flash.filters::BitmapFilter", "flash.filters::BitmapFilterQuality",
            "flash.filters::BitmapFilterType", "flash.filters::DisplacementMapFilterMode",
            "flash.printing::PrintJobOrientation", "flash.sampler::DeleteObjectSample",
            "flash.sampler::NewObjectSample", "flash.sampler::Sample",
            "flash.sampler::StackFrame", "flash.system::IMEConversionMode",
            "flash.system::SecurityDomain", "flash.system::SecurityPanel",
            "flash.text::AntiAliasType", "flash.text::FontStyle",
            "flash.text::FontType", "flash.text::GridFitType",
            "flash.text::StaticText", "flash.text::TextColorType",
            "flash.text::TextDisplayMode", "flash.text::TextFieldAutoSize",
            "flash.text::TextFieldType", "flash.text::TextFormatAlign",
            "flash.text::TextFormatDisplay", "flash.text::TextRenderer",
            "flash.trace::Trace", "flash.ui::KeyLocation",
            "flash.ui::Keyboard", "flash.ui::Mouse",
            "flash.utils::Endian", "flash.utils::Proxy",
            "flash.xml::XMLNodeType"
        )
    ) + (
        ("Class", "instance", "get", ("prototype",)),
        ("Function", "instance", "get", ("prototype",)),
        ("Function", "instance", "set", ("prototype",)),
    ),
    "ClassLengths": tuple(
        (name, "static", "const", ("length",))
        for name in ("Error", "ArgumentError", "Array", "Boolean", "DefinitionError", "EvalError", "Namespace",
                     "QName", "RangeError", "ReferenceError", "RegExp", "SecurityError", "SyntaxError", "TypeError",
                     "URIError", "UninitializedError", "VerifyError")
    ),
    "Spectrum": (
        ("flash.media::SoundMixer", "static", "method", ("areSoundsInaccessible", "computeSpectrum")),
    ),
    "Audio": (
        ("flash.display::Sprite", "instance", "get", ("soundTransform",)),
        ("flash.display::Sprite", "instance", "set", ("soundTransform",)),
        ("flash.display::SimpleButton", "instance", "get", ("soundTransform",)),
        ("flash.display::SimpleButton", "instance", "set", ("soundTransform",)),
        ("flash.media::Camera", "instance", "constructor", ("Camera",)),
        ("flash.media::Microphone", "instance", "constructor", ("Microphone",)),
        ("flash.media::Sound", "instance", "constructor", ("Sound",)),
        ("flash.media::Sound", "instance", "get", ("bytesTotal", "id3", "isBuffering", "url")),
        ("flash.media::Sound", "instance", "method", ("close", "load")),
        ("flash.media::SoundChannel", "instance", "constructor", ("SoundChannel",)),
        ("flash.media::SoundChannel", "instance", "get", ("leftPeak", "position", "rightPeak", "soundTransform")),
        ("flash.media::SoundChannel", "instance", "set", ("soundTransform",)),
        ("flash.media::SoundChannel", "instance", "method", ("stop",)),
        ("flash.media::SoundMixer", "instance", "constructor", ("SoundMixer",)),
        ("flash.media::SoundMixer", "static", "method", ("stopAll",)),
        ("flash.media::SoundMixer", "static", "get", ("soundTransform",)),
        ("flash.media::SoundMixer", "static", "set", ("soundTransform",)),
    ),
}
for movie, groups in OWNER_CASES.items():
    for owner, side, kind, members in groups:
        for member in members:
            RUNTIME_CASES[(owner, side, kind, member, "")] = f"flashvm_swf9_Player9{movie}_false"
