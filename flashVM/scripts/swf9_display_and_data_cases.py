# Copyright (c) 2026 bhgv
# EN: Associate display, text formatting and VFS declarations with their SWF 9 playback tests.
# RU: Сопоставить объявления сцены, оформления текста и VFS с проверками воспроизведения SWF 9.

STAGE_SETTERS = (
    "accessibilityImplementation", "accessibilityProperties", "alpha", "blendMode", "cacheAsBitmap",
    "contextMenu", "filters", "focusRect", "height", "mask", "mouseEnabled", "name", "opaqueBackground",
    "rotation", "scale9Grid", "scaleX", "scaleY", "scrollRect", "tabEnabled", "tabIndex", "transform",
    "visible", "width", "x", "y", "align", "scaleMode", "quality", "showDefaultContextMenu", "mouseChildren",
)  # Rejected inherited setters and writable Stage settings in the same fixture.
FORMAT_FIELDS = (
    "align", "blockIndent", "bold", "bullet", "color", "display", "font", "indent", "italic", "kerning",
    "leading", "leftMargin", "letterSpacing", "rightMargin", "size", "tabStops", "target", "underline", "url",
)  # Read and written by Player9TextFormat.
REQUEST_FIELDS = ("contentType", "data", "digest", "method", "requestHeaders", "url")  # Writable URLRequest fields.

CASES = {  # Registered CTest case and declarations actually exercised by it.
    "flashvm_swf9_StageRender_false": (
        ("flash.display::Stage", "method", ("invalidate",)),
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
        ("flash.display::LoaderInfo", "get", ("bytesLoaded", "bytesTotal")),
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
