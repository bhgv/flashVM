# Copyright (c) 2026 bhgv
# EN: Associate display, text formatting and VFS declarations with their SWF 9 playback tests.
# RU: Сопоставить объявления сцены, оформления текста и VFS с проверками воспроизведения SWF 9.

STAGE_SETTERS = (
    "accessibilityImplementation", "accessibilityProperties", "alpha", "blendMode", "cacheAsBitmap",
    "contextMenu", "filters", "focusRect", "height", "mask", "mouseEnabled", "name", "opaqueBackground",
    "rotation", "scale9Grid", "scaleX", "scaleY", "scrollRect", "tabEnabled", "tabIndex", "transform",
    "visible", "width", "x", "y", "align", "scaleMode", "quality", "showDefaultContextMenu", "mouseChildren",
    "stageWidth", "stageHeight",
)  # Rejected inherited setters and writable Stage settings in the same fixture.
FORMAT_FIELDS = (
    "align", "blockIndent", "bold", "bullet", "color", "display", "font", "indent", "italic", "kerning",
    "leading", "leftMargin", "letterSpacing", "rightMargin", "size", "tabStops", "target", "underline", "url",
)  # Read and written by Player9TextFormat.
REQUEST_FIELDS = ("contentType", "data", "digest", "method", "requestHeaders", "url")  # Writable URLRequest fields.
BUTTON_FIELDS = (
    "downState", "enabled", "hitTestState", "overState", "trackAsMenu", "upState",
)  # Typed state selectors and input policy checked by the host gesture.

CASES = {  # Registered CTest case and declarations actually exercised by it.
    "flashvm_swf9_StageRender_false": (
        ("flash.display::Stage", "method", ("invalidate",)),
    ),
    "flashvm_swf9_StageFrameRate_false": (
        ("flash.display::Stage", "set", ("frameRate",)),
    ),
    "flashvm_swf9_Player9ButtonMenu_false": (
        ("flash.display::SimpleButton", "get", BUTTON_FIELDS),
        ("flash.display::SimpleButton", "set", BUTTON_FIELDS),
    ),
    "flashvm_swf9_Player9SharedObject_false": (
        ("flash.net::SharedObject", "get", ("client",)),
        ("flash.net::SharedObject", "set", ("client",)),
        ("flash.net::SharedObject", "get", ("data", "size")),
        ("flash.net::SharedObject", "method", ("clear", "flush", "setProperty")),
    ),
    "flashvm_swf9_Player9SharedObjectEncoding_false": (
        ("flash.net::SharedObject", "get", ("objectEncoding",)),
        ("flash.net::SharedObject", "set", ("objectEncoding",)),
    ),
    "flashvm_swf9_Player9XMLTree_false": (
        ("flash.xml::XMLDocument", "method", ("createElement", "createTextNode", "toString")),
        ("flash.xml::XMLDocument", "slot", ("docTypeDecl", "xmlDecl")),
        ("flash.xml::XMLNode", "get", ("attributes", "localName", "namespaceURI", "prefix")),
        ("flash.xml::XMLNode", "set", ("attributes",)),
        ("flash.xml::XMLNode", "method", ("getNamespaceForPrefix", "getPrefixForNamespace", "hasChildNodes",
                                        "insertBefore", "removeNode")),
        ("flash.xml::XMLNode", "slot", ("lastChild", "nextSibling", "nodeType", "nodeValue", "previousSibling")),
    ),
    "flashvm_swf9_Player9TextField_false": (
        ("flash.text::TextField", "get", ("autoSize", "background", "backgroundColor", "border", "borderColor",
                                        "bottomScrollV", "condenseWhite", "displayAsPassword", "embedFonts",
                                        "htmlText", "maxChars", "maxScrollH", "maxScrollV", "mouseWheelEnabled",
                                        "multiline", "restrict", "scrollH", "scrollV", "selectable", "selectedText",
                                        "textColor", "type", "wordWrap")),
        ("flash.text::TextField", "set", ("border", "borderColor", "condenseWhite", "maxChars",
                                        "mouseWheelEnabled", "restrict", "scrollH", "selectable", "textColor")),
    ),
    "flashvm_swf9_Player9Socket_false": (
        ("flash.net::Socket", "constructor", ("Socket",)),
        ("flash.net::Socket", "get", ("bytesAvailable", "connected", "endian", "objectEncoding")),
        ("flash.net::Socket", "set", ("endian", "objectEncoding")),
        ("flash.net::Socket", "method", ("close", "connect", "flush", "readBoolean", "readByte", "readBytes",
                                        "readDouble", "readFloat", "readInt", "readMultiByte", "readObject",
                                        "readShort", "readUTF", "readUTFBytes", "readUnsignedByte",
                                        "readUnsignedInt", "readUnsignedShort", "writeBoolean", "writeByte",
                                        "writeBytes", "writeDouble", "writeFloat", "writeInt", "writeMultiByte",
                                        "writeObject", "writeShort", "writeUTF", "writeUTFBytes", "writeUnsignedInt")),
    ),
    "flashvm_swf9_Player9Viewport_false": (
        ("flash.display::DisplayObject", "get", ("opaqueBackground", "scrollRect")),
        ("flash.display::DisplayObject", "set", ("opaqueBackground", "scrollRect")),
    ),
    "flashvm_swf9_Player9Fullscreen_false": (
        ("flash.display::Stage", "get", ("displayState", "fullScreenHeight", "fullScreenSourceRect", "fullScreenWidth")),
        ("flash.display::Stage", "set", ("displayState", "fullScreenSourceRect")),
    ),
    "flashvm_swf9_Player9StageMembers_false": (
        ("flash.display::Stage", "get", ("align", "frameRate", "height", "mouseChildren", "numChildren", "quality",
                                       "scaleMode", "showDefaultContextMenu", "stageHeight", "stageWidth",
                                       "tabChildren", "textSnapshot", "width")),
        ("flash.display::Stage", "set", STAGE_SETTERS),
        ("flash.display::Stage", "method", ("addChild", "addChildAt", "addEventListener", "dispatchEvent",
                                          "hasEventListener", "removeChildAt", "setChildIndex", "swapChildrenAt", "willTrigger")),
        ("flash.display::DisplayObject", "get", ("alpha", "rotation", "root", "scaleX", "scaleY", "stage", "visible")),
    ),
    "flashvm_swf9_Player9TextFormat_false": (
        ("flash.text::TextFormat", "constructor", ("TextFormat",)),
        ("flash.text::TextFormat", "get", FORMAT_FIELDS),
        ("flash.text::TextFormat", "set", FORMAT_FIELDS),
    ),
    "flashvm_swf9_Player9URLRequest_false": (
        ("flash.net::URLRequest", "constructor", ("URLRequest",)),
        ("flash.net::URLRequest", "get", REQUEST_FIELDS),
        ("flash.net::URLRequest", "set", REQUEST_FIELDS),
    ),
    "flashvm_swf9_Order": (
        ("flash.display::DisplayObjectContainer", "get", ("numChildren",)),
        ("flash.display::DisplayObjectContainer", "method", ("addChild", "addChildAt", "contains", "getChildAt",
                                                           "getChildByName", "getChildIndex", "setChildIndex",
                                                           "swapChildren", "swapChildrenAt")),
        ("flash.display::DisplayObject", "get", ("x",)),
        ("flash.display::DisplayObject", "set", ("name", "x", "y")),
        ("flash.display::Graphics", "method", ("beginFill",)),
    ),
    "flashvm_swf9_Events": (
        ("flash.display::DisplayObjectContainer", "method", ("removeChild",)),
    ),
    "flashvm_swf9_Graphics_false": (
        ("flash.display::DisplayObject", "set", ("visible",)),
        ("flash.display::DisplayObjectContainer", "method", ("removeChildAt",)),
        ("flash.display::MovieClip", "constructor", ("MovieClip",)),
        ("flash.display::Sprite", "constructor", ("Sprite",)),
        ("flash.display::Graphics", "method", ("beginGradientFill", "clear", "curveTo", "drawCircle", "drawEllipse",
                                              "drawRoundRect", "lineGradientStyle", "lineStyle", "lineTo", "moveTo")),
    ),
    "flashvm_swf9_DisplayOptions_false": (
        ("flash.display::DisplayObject", "get", ("blendMode",)),
        ("flash.display::DisplayObject", "set", ("blendMode",)),
    ) + tuple(
        ("flash.display::" + name, "constructor", (name,))
        for name in ("ActionScriptVersion", "BitmapDataChannel", "BlendMode", "CapsStyle", "GradientType",
                     "InterpolationMethod", "JointStyle", "LineScaleMode", "PixelSnapping", "SWFVersion",
                     "SpreadMethod", "StageAlign", "StageDisplayState", "StageQuality", "StageScaleMode")
    ) + tuple(
        ("flash.net::" + name, "constructor", (name,))
        for name in ("ObjectEncoding", "SharedObjectFlushStatus", "URLLoaderDataFormat", "URLRequestMethod")
    ),
    "flashvm_swf9_LoaderMetadata_false": (
        ("flash.display::LoaderInfo", "get", ("actionScriptVersion", "content", "frameRate", "height", "loader",
                                            "swfVersion", "width")),
        ("flash.display::Loader", "get", ("content", "contentLoaderInfo")),
        ("flash.display::Loader", "method", ("loadBytes",)),
        ("flash.display::DisplayObject", "get", ("loaderInfo",)),
        ("flash.display::DisplayObject", "set", ("scaleX", "scaleY")),
    ),
    "flashvm_swf9_LoaderBytes": (
        ("flash.display::LoaderInfo", "get", ("applicationDomain", "contentType", "url")),
    ),
    "flashvm_swf9_LoaderStream_false": (
        ("flash.display::Loader", "method", ("close", "load", "unload")),
        ("flash.display::LoaderInfo", "get", ("bytes", "bytesLoaded", "bytesTotal", "loaderURL")),
    ),
    "flashvm_swf9_Transform_false": (
        ("flash.display::DisplayObject", "get", ("transform", "y")),
        ("flash.display::DisplayObject", "set", ("transform",)),
    ),
    "flashvm_swf9_Player9Services_false": (
        ("flash.net::URLStream", "get", ("objectEncoding",)),
        ("flash.net::URLStream", "set", ("objectEncoding",)),
        ("flash.net::URLStream", "method", ("readBoolean", "readByte", "readBytes", "readDouble", "readFloat",
                                          "readInt", "readObject", "readShort", "readUTF", "readUTFBytes", "readUnsignedByte")),
    ),
}

DISPLAY_AND_DATA_CASES = {}  # Declaration keys used by the Player 9 catalogue.
for case, groups in CASES.items():
    for owner, kind, members in groups:
        for member in members:
            DISPLAY_AND_DATA_CASES[(owner, "instance", kind, member, "")] = case

DISPLAY_AND_DATA_CASES[("flash.net::SharedObject", "static", "method", "getLocal", "")] = (
    "flashvm_swf9_Player9SharedObject_false"
)
for kind in ("get", "set"):
    DISPLAY_AND_DATA_CASES[("flash.net::SharedObject", "static", kind, "defaultObjectEncoding", "")] = (
        "flashvm_swf9_Player9SharedObjectEncoding_false"
    )

# EN: Keep the namespaced interface declarations distinct from the classes implementing them.
# RU: Различать объявления в пространствах имён интерфейса и реализующих классов.
DATA_INTERFACES = (
    ("IDataInput", "get", ("bytesAvailable", "objectEncoding")),
    ("IDataInput", "set", ("endian", "objectEncoding")),
    ("IDataInput", "method", ("readByte", "readBytes", "readDouble", "readFloat", "readInt", "readShort",
                              "readUTF", "readUTFBytes", "readUnsignedByte", "readUnsignedInt", "readUnsignedShort")),
    ("IDataOutput", "method", ("writeByte", "writeBytes", "writeDouble", "writeFloat", "writeInt", "writeShort",
                               "writeUTF", "writeUTFBytes", "writeUnsignedInt")),
)
for interface, kind, members in DATA_INTERFACES:
    for member in members:
        DISPLAY_AND_DATA_CASES[(f"flash.utils::{interface}", "instance", kind, member, f"flash.utils:{interface}")] = (
            "flashvm_swf9_Player9DataInterfaces_false"
        )
