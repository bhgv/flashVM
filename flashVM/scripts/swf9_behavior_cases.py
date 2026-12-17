# Copyright (c) 2026 bhgv
# EN: Link individual Player 9 traits to the SWF 9 tests that exercise them.
# RU: Связать отдельные члены Player 9 с проверками поведения в SWF 9.


# EN: Associate individual declarations with registered cases. CTest runs those cases separately.
# RU: Сопоставить объявления с зарегистрированными проверками, которые CTest запускает отдельно.
REFERENCE_CASES = {
    ("flash.display::BitmapData", "instance", "method", "colorTransform", ""):
        "flashvm_swf9_reference_bitmapdata_colortransform_oob",
    ("flash.display::BitmapData", "instance", "method", "copyChannel", ""):
        "flashvm_swf9_reference_bitmapdata_copychannel_clip",
    ("flash.display::BitmapDataChannel", "static", "const", "GREEN", ""):
        "flashvm_swf9_reference_bitmapdata_copychannel_clip",
    ("flash.display::BitmapDataChannel", "static", "const", "RED", ""):
        "flashvm_swf9_reference_bitmapdata_copychannel_clip",
    ("flash.display::BitmapData", "instance", "method", "draw", ""):
        "flashvm_swf9_reference_bitmapdata_draw_alpha_erase",
    ("flash.display::BitmapData", "instance", "method", "floodFill", ""):
        "flashvm_swf9_reference_bitmapdata_flood_boundaries",
    ("flash.display::BitmapData", "instance", "method", "fillRect", ""):
        "flashvm_swf9_reference_bitmapdata_rectangle_rounding",
    ("flash.display::BitmapData", "instance", "method", "getPixel32", ""):
        "flashvm_swf9_reference_bitmapdata_rectangle_rounding",
    ("flash.display::BitmapData", "instance", "method", "getPixels", ""):
        "flashvm_swf9_reference_bitmapdata_rectangle_rounding",
    ("flash.display::BitmapData", "instance", "method", "scroll", ""):
        "flashvm_swf9_reference_bitmapdata_scroll_overlap",
    ("flash.display::DisplayObject", "instance", "get", "name", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.display::InteractiveObject", "instance", "set", "focusRect", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.display::Sprite", "instance", "set", "buttonMode", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.events::FocusEvent", "instance", "get", "relatedObject", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.events::FocusEvent", "instance", "method", "toString", ""):
        "flashvm_swf9_reference_focus_events_code",
    ("flash.media::Video", "instance", "constructor", "Video", ""):
        "flashvm_swf9_reference_flash_media_video_constructor",
    ("flash.media::Video", "instance", "get", "videoHeight", ""):
        "flashvm_swf9_reference_flash_media_video_constructor",
    ("flash.media::Video", "instance", "get", "videoWidth", ""):
        "flashvm_swf9_reference_flash_media_video_constructor",
    ("flash.media::SoundMixer", "static", "get", "bufferTime", ""):
        "flashvm_swf9_reference_soundmixer_buffertime",
    ("flash.media::SoundMixer", "static", "set", "bufferTime", ""):
        "flashvm_swf9_reference_soundmixer_buffertime",
    ("flash.display::Stage", "instance", "set", "focus", ""):
        "flashvm_swf9_reference_focus_stage",
    ("flash.utils::IDataInput", "instance", "method", "readBoolean", "flash.utils:IDataInput"):
        "flashvm_swf9_ByteArray",
    ("flash.utils::IDataInput", "instance", "method", "readMultiByte", "flash.utils:IDataInput"):
        "flashvm_swf9_ByteArray",
    ("flash.utils::IDataInput", "instance", "method", "readObject", "flash.utils:IDataInput"):
        "flashvm_swf9_AMF",
    ("flash.utils::IDataInput", "instance", "get", "endian", "flash.utils:IDataInput"):
        "flashvm_swf9_AMF",
    ("flash.utils::IDataOutput", "instance", "method", "writeBoolean", "flash.utils:IDataOutput"):
        "flashvm_swf9_ByteArray",
    ("flash.utils::IDataOutput", "instance", "method", "writeMultiByte", "flash.utils:IDataOutput"):
        "flashvm_swf9_ByteArray",
    ("flash.utils::IDataOutput", "instance", "method", "writeObject", "flash.utils:IDataOutput"):
        "flashvm_swf9_AMF",
    ("flash.utils::IDataOutput", "instance", "get", "objectEncoding", "flash.utils:IDataOutput"):
        "flashvm_swf9_AMF",
    ("flash.utils::IDataOutput", "instance", "set", "objectEncoding", "flash.utils:IDataOutput"):
        "flashvm_swf9_AMF",
    ("flash.utils::IDataOutput", "instance", "set", "endian", "flash.utils:IDataOutput"):
        "flashvm_swf9_AMF",
    ("flash.utils::IDataOutput", "instance", "get", "endian", "flash.utils:IDataOutput"):
        "flashvm_swf9_AMF",
}


# EN: Associate declarations with the named CTest corpus cases that exercise them.
# RU: Сопоставить объявления с именованными проверками корпуса CTest, в которых они используются.
CORPUS_CASES = {
    "flashvm_swf9_BitmapDissolve_false": (
        ("flash.display::BitmapData", "instance", "method", ("pixelDissolve",)),
    ),
    "flashvm_swf9_Date": (
        ("Date", "instance", "constructor", ("Date",)),
        ("Date", "instance", "get", ("date", "dateUTC", "dayUTC", "fullYear", "fullYearUTC", "hours", "hoursUTC",
                                       "millisecondsUTC", "minutes", "minutesUTC", "month", "monthUTC",
                                       "secondsUTC", "time", "timezoneOffset")),
        ("Date", "instance", "set", ("hoursUTC", "monthUTC", "time")),
        ("Date", "static", "const", ("length",)),
        ("Date", "static", "method", ("UTC", "parse")),
    ),
    "flashvm_swf9_Timers": (
        ("flash.utils::Timer", "instance", "constructor", ("Timer",)),
        ("flash.utils::Timer", "instance", "get", ("currentCount", "delay", "repeatCount", "running")),
        ("flash.utils::Timer", "instance", "set", ("delay", "repeatCount")),
        ("flash.utils::Timer", "instance", "method", ("reset", "start", "stop")),
        ("flash.events::TimerEvent", "static", "const", ("TIMER", "TIMER_COMPLETE")),
        ("flash.events::TimerEvent", "instance", "constructor", ("TimerEvent",)),
        ("flash.events::TimerEvent", "instance", "method", ("clone", "toString", "updateAfterEvent")),
    ),
    "flashvm_swf9_AMF": (
        ("flash.net::ObjectEncoding", "static", "const", ("AMF0", "AMF3", "DEFAULT")),
        ("flash.utils::ByteArray", "instance", "get", ("objectEncoding",)),
        ("flash.utils::ByteArray", "instance", "set", ("objectEncoding",)),
        ("flash.utils::ByteArray", "static", "get", ("defaultObjectEncoding",)),
        ("flash.utils::ByteArray", "static", "set", ("defaultObjectEncoding",)),
    ),
    "flashvm_swf9_ArrayMutation_false": (
        ("Array", "instance", "constructor", ("Array",)),
        ("Array", "instance", "get", ("length",)),
        ("Array", "instance", "set", ("length",)),
        ("Array", "static", "const", ("DESCENDING",)),
    ),
    "flashvm_swf9_Bitmaps": (
        ("flash.display::Bitmap", "instance", "constructor", ("Bitmap",)),
        ("flash.display::Bitmap", "instance", "get", ("bitmapData", "pixelSnapping", "smoothing")),
        ("flash.display::Bitmap", "instance", "set", ("bitmapData", "smoothing")),
        ("flash.display::BitmapData", "instance", "constructor", ("BitmapData",)),
        ("flash.display::BitmapData", "instance", "get", ("rect", "transparent")),
        ("flash.display::BitmapData", "instance", "method",
         ("clone", "compare", "copyPixels", "dispose", "getColorBoundsRect", "getPixel", "hitTest",
          "merge", "noise", "setPixel", "setPixel32", "setPixels", "threshold")),
        ("flash.display::DisplayObject", "instance", "method",
         ("getBounds", "globalToLocal", "hitTestObject", "hitTestPoint", "localToGlobal")),
        ("flash.display::Graphics", "instance", "method", ("beginBitmapFill", "drawRect", "endFill")),
        ("flash.display::PixelSnapping", "static", "const", ("NEVER",)),
        ("flash.display::Shape", "instance", "constructor", ("Shape",)),
        ("flash.display::Shape", "instance", "get", ("graphics",)),
        ("flash.geom::ColorTransform", "instance", "constructor", ("ColorTransform",)),
        ("flash.geom::ColorTransform", "instance", "slot",
         ("alphaMultiplier", "alphaOffset", "blueMultiplier", "blueOffset", "greenMultiplier",
          "greenOffset", "redMultiplier", "redOffset")),
        ("flash.geom::ColorTransform", "instance", "get", ("color",)),
        ("flash.geom::ColorTransform", "instance", "set", ("color",)),
        ("flash.geom::ColorTransform", "instance", "method", ("concat",)),
        ("flash.geom::Rectangle", "instance", "method", ("containsPoint",)),
        ("flash.utils::ByteArray", "instance", "constructor", ("ByteArray",)),
        ("flash.utils::ByteArray", "instance", "get", ("bytesAvailable", "endian", "length", "position")),
        ("flash.utils::ByteArray", "instance", "set", ("endian", "position")),
        ("flash.utils::ByteArray", "instance", "method", ("readUnsignedInt", "writeByte", "writeUnsignedInt")),
        ("flash.utils::Endian", "static", "const", ("BIG_ENDIAN", "LITTLE_ENDIAN")),
    ),
    "flashvm_swf9_ByteArray": (
        ("flash.utils::ByteArray", "instance", "method", (
            "compress", "readBoolean", "readByte", "readBytes", "readDouble", "readFloat", "readInt",
            "readMultiByte", "readShort", "readUTFBytes", "readUnsignedByte", "readUnsignedShort",
            "toString", "uncompress", "writeBoolean", "writeBytes", "writeDouble", "writeFloat", "writeInt",
            "writeMultiByte", "writeShort", "writeUTFBytes")),
        ("flash.utils::ByteArray", "instance", "set", ("length",)),
    ),
    "flashvm_swf9_Events": (
        ("flash.events::Event", "instance", "get", ("bubbles", "cancelable")),
        ("flash.events::Event", "instance", "method",
         ("clone", "formatToString", "stopImmediatePropagation", "stopPropagation", "toString")),
        ("flash.events::Event", "static", "const", ("ENTER_FRAME", "RESIZE")),
        ("flash.events::EventDispatcher", "instance", "method", ("removeEventListener",)),
        ("flash.events::FocusEvent", "instance", "constructor", ("FocusEvent",)),
        ("flash.events::FocusEvent", "instance", "get", ("keyCode", "shiftKey")),
        ("flash.events::FocusEvent", "instance", "set", ("keyCode", "relatedObject", "shiftKey")),
        ("flash.events::FocusEvent", "instance", "method", ("clone",)),
        ("flash.events::KeyboardEvent", "instance", "constructor", ("KeyboardEvent",)),
        ("flash.events::KeyboardEvent", "instance", "get", ("altKey", "charCode", "ctrlKey", "keyCode", "keyLocation", "shiftKey")),
        ("flash.events::KeyboardEvent", "instance", "set", ("altKey", "charCode", "ctrlKey", "keyCode", "keyLocation", "shiftKey")),
        ("flash.events::KeyboardEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::KeyboardEvent", "static", "const", ("KEY_DOWN",)),
        ("flash.events::MouseEvent", "instance", "constructor", ("MouseEvent",)),
        ("flash.events::MouseEvent", "instance", "get",
         ("altKey", "buttonDown", "ctrlKey", "delta", "localX", "localY", "relatedObject", "shiftKey", "stageX", "stageY")),
        ("flash.events::MouseEvent", "instance", "set",
         ("altKey", "buttonDown", "ctrlKey", "delta", "localX", "localY", "shiftKey")),
        ("flash.events::MouseEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::MouseEvent", "static", "const", ("MOUSE_DOWN",)),
        ("flash.events::ProgressEvent", "instance", "constructor", ("ProgressEvent",)),
        ("flash.events::ProgressEvent", "instance", "get", ("bytesLoaded", "bytesTotal")),
        ("flash.events::ProgressEvent", "instance", "set", ("bytesLoaded", "bytesTotal")),
        ("flash.events::ProgressEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::ProgressEvent", "static", "const", ("PROGRESS", "SOCKET_DATA")),
    ),
    "flashvm_swf9_DispatcherTarget_false": (
        ("flash.events::Event", "instance", "constructor", ("Event",)),
        ("flash.events::Event", "instance", "get", ("currentTarget", "eventPhase", "target")),
        ("flash.events::Event", "instance", "method", ("isDefaultPrevented", "preventDefault")),
        ("flash.events::EventDispatcher", "instance", "constructor", ("EventDispatcher",)),
        ("flash.events::EventDispatcher", "instance", "method",
         ("addEventListener", "dispatchEvent", "hasEventListener", "willTrigger")),
    ),
    "flashvm_swf9_EventAccessor_false": (
        ("flash.events::ActivityEvent", "instance", "constructor", ("ActivityEvent",)),
        ("flash.events::ActivityEvent", "instance", "get", ("activating",)),
        ("flash.events::ActivityEvent", "instance", "set", ("activating",)),
        ("flash.events::ActivityEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::FullScreenEvent", "instance", "constructor", ("FullScreenEvent",)),
        ("flash.events::FullScreenEvent", "instance", "get", ("fullScreen",)),
        ("flash.events::FullScreenEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::HTTPStatusEvent", "instance", "constructor", ("HTTPStatusEvent",)),
        ("flash.events::HTTPStatusEvent", "instance", "get", ("status",)),
        ("flash.events::HTTPStatusEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::StatusEvent", "instance", "constructor", ("StatusEvent",)),
        ("flash.events::StatusEvent", "instance", "get", ("code", "level")),
        ("flash.events::StatusEvent", "instance", "set", ("code", "level")),
        ("flash.events::StatusEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::DataEvent", "instance", "constructor", ("DataEvent",)),
        ("flash.events::DataEvent", "instance", "get", ("data",)),
        ("flash.events::DataEvent", "instance", "set", ("data",)),
        ("flash.events::DataEvent", "instance", "method", ("clone",)),
        ("flash.events::IOErrorEvent", "instance", "constructor", ("IOErrorEvent",)),
        ("flash.events::TextEvent", "instance", "set", ("text",)),
    ),
    "flashvm_swf9_EventSubclass_false": (
        ("flash.events::Event", "static", "const", (
            "ACTIVATE", "ADDED", "ADDED_TO_STAGE", "CANCEL", "CHANGE", "CLOSE", "COMPLETE", "CONNECT",
            "DEACTIVATE", "ENTER_FRAME", "FULLSCREEN", "ID3", "INIT", "MOUSE_LEAVE", "OPEN", "REMOVED",
            "REMOVED_FROM_STAGE", "RENDER", "RESIZE", "SCROLL", "SELECT", "SOUND_COMPLETE",
            "TAB_CHILDREN_CHANGE", "TAB_ENABLED_CHANGE", "TAB_INDEX_CHANGE", "UNLOAD")),
        ("flash.events::EventDispatcher", "instance", "method", ("toString",)),
        ("flash.events::EventPhase", "static", "const", ("AT_TARGET", "BUBBLING_PHASE", "CAPTURING_PHASE")),
    ),
    "flashvm_swf9_E4XNamespace_false": (
        ("Namespace", "instance", "constructor", ("Namespace",)),
        ("Namespace", "instance", "get", ("prefix", "uri")),
        ("QName", "instance", "constructor", ("QName",)),
        ("QName", "instance", "get", ("localName", "uri")),
        ("XML", "instance", "constructor", ("XML",)),
    ),
    "flashvm_swf9_E4XSettings_false": (
        ("XML", "static", "get",
         ("ignoreComments", "ignoreProcessingInstructions", "ignoreWhitespace", "prettyIndent", "prettyPrinting")),
        ("XML", "static", "set",
         ("ignoreComments", "ignoreProcessingInstructions", "ignoreWhitespace", "prettyIndent", "prettyPrinting")),
    ),
    "flashvm_swf9_E4XTreeEdit_false": (
        ("XMLList", "instance", "constructor", ("XMLList",)),
    ),
    "flashvm_swf9_Filters": (
        ("flash.display::BitmapData", "instance", "method", ("applyFilter", "generateFilterRect")),
        ("flash.display::BitmapData", "instance", "get", ("width",)),
        ("flash.display::DisplayObject", "instance", "get", ("cacheAsBitmap", "filters")),
        ("flash.display::DisplayObject", "instance", "set", ("cacheAsBitmap", "filters")),
        ("flash.filters::BevelFilter", "instance", "get", ("type",)),
        ("flash.filters::BevelFilter", "instance", "set", ("type",)),
        ("flash.filters::BlurFilter", "instance", "get", ("blurX", "quality")),
        ("flash.filters::ColorMatrixFilter", "instance", "set", ("matrix",)),
        ("flash.filters::DisplacementMapFilter", "instance", "get", ("mapBitmap", "mapPoint", "mode")),
        ("flash.filters::DropShadowFilter", "instance", "get", ("color",)),
        ("flash.filters::GradientBevelFilter", "instance", "get", ("quality",)),
        ("flash.filters::GradientBevelFilter", "instance", "set", ("quality",)),
        ("flash.filters::GradientGlowFilter", "instance", "get", ("ratios",)),
    ),
    "flashvm_swf9_FocusReentrant_false": (
        ("flash.display::SimpleButton", "instance", "constructor", ("SimpleButton",)),
        ("flash.display::SimpleButton", "instance", "get", ("useHandCursor",)),
        ("flash.display::SimpleButton", "instance", "set", ("useHandCursor",)),
        ("flash.display::Sprite", "instance", "get", ("useHandCursor",)),
        ("flash.display::Sprite", "instance", "set", ("useHandCursor",)),
        ("flash.display::Stage", "instance", "get", ("focus",)),
        ("flash.events::Event", "instance", "get", ("type",)),
        ("flash.events::FocusEvent", "static", "const", ("FOCUS_IN", "FOCUS_OUT")),
    ),
    "flashvm_swf9_GeometryEdges_false": (
        ("flash.geom::Point", "instance", "get", ("length",)),
        ("flash.geom::Point", "instance", "method", ("add", "clone", "equals", "normalize", "offset", "subtract")),
        ("flash.geom::Rectangle", "instance", "get", ("left", "right", "top", "bottom", "topLeft", "bottomRight", "size")),
        ("flash.geom::Rectangle", "instance", "set", ("left", "right", "top", "bottom", "topLeft", "bottomRight", "size")),
        ("flash.geom::Rectangle", "instance", "method", (
            "clone", "contains", "equals", "inflate", "intersection", "intersects", "isEmpty",
            "offset", "setEmpty", "toString", "union")),
        ("flash.geom::Matrix", "instance", "method", (
            "concat", "createBox", "createGradientBox", "identity", "rotate", "scale", "translate")),
        ("flash.geom::Matrix", "instance", "slot", ("a", "b", "c", "d", "tx", "ty")),
        ("flash.geom::ColorTransform", "instance", "method", ("toString",)),
    ),
    "flashvm_swf9_TextCharacters_false": (
        ("flash.text::TextField", "instance", "method", ("getCharBoundaries", "getCharIndexAtPoint")),
    ),
    "flashvm_swf9_TextSelection": (
        ("flash.text::TextField", "instance", "get",
         ("alwaysShowSelection", "caretIndex", "selectionBeginIndex", "selectionEndIndex")),
        ("flash.text::TextField", "instance", "set", ("alwaysShowSelection",)),
        ("flash.text::TextField", "instance", "method", ("setSelection", "replaceSelectedText")),
    ),
    "flashvm_swf9_Text": (
        ("flash.text::TextField", "instance", "constructor", ("TextField",)),
        ("flash.text::TextField", "instance", "get", ("defaultTextFormat", "length", "numLines", "text", "textWidth", "textHeight")),
        ("flash.text::TextField", "instance", "set",
         ("autoSize", "background", "backgroundColor", "defaultTextFormat", "displayAsPassword", "htmlText",
          "multiline", "scrollV", "text", "type", "wordWrap")),
        ("flash.text::TextField", "instance", "method",
         ("appendText", "getFirstCharInParagraph", "getLineIndexAtPoint", "getLineIndexOfChar", "getLineLength",
          "getLineMetrics", "getLineOffset", "getLineText", "getParagraphLength", "getTextFormat", "replaceText",
          "setTextFormat")),
        ("flash.text::TextFieldAutoSize", "static", "const", ("NONE",)),
        ("flash.text::TextFieldType", "static", "const", ("INPUT",)),
        ("flash.text::TextFormat", "instance", "constructor", ("TextFormat",)),
        ("flash.text::TextFormat", "instance", "get", ("align", "color", "size")),
        ("flash.text::TextFormat", "instance", "set", ("align",)),
        ("flash.text::TextFormatAlign", "static", "const", ("LEFT", "CENTER", "RIGHT", "JUSTIFY")),
        ("flash.text::FontStyle", "static", "const", ("BOLD", "BOLD_ITALIC", "ITALIC", "REGULAR")),
        ("flash.text::FontType", "static", "const", ("DEVICE", "EMBEDDED")),
        ("flash.text::TextLineMetrics", "instance", "slot", ("height", "descent")),
    ),
    "flashvm_swf9_Transform_false": (
        ("flash.geom::Transform", "instance", "constructor", ("Transform",)),
        ("flash.geom::Transform", "instance", "get", (
            "matrix", "concatenatedMatrix", "colorTransform", "concatenatedColorTransform", "pixelBounds")),
        ("flash.geom::Transform", "instance", "set", ("matrix", "colorTransform")),
    ),
    "flashvm_swf9_GeometryMethods_false": (
        ("flash.display::Graphics", "instance", "method", ("drawRoundRectComplex",)),
        ("flash.geom::Point", "instance", "constructor", ("Point",)),
        ("flash.geom::Point", "instance", "method", ("toString",)),
        ("flash.geom::Point", "instance", "slot", ("x", "y")),
        ("flash.geom::Point", "static", "method", ("distance", "interpolate", "polar")),
        ("flash.geom::Rectangle", "instance", "constructor", ("Rectangle",)),
        ("flash.geom::Rectangle", "instance", "method", ("containsRect", "inflatePoint", "offsetPoint")),
        ("flash.geom::Rectangle", "instance", "slot", ("x", "y", "width", "height")),
        ("flash.geom::Matrix", "instance", "constructor", ("Matrix",)),
        ("flash.geom::Matrix", "instance", "method",
         ("clone", "deltaTransformPoint", "invert", "toString", "transformPoint")),
    ),
    "flashvm_swf9_Playhead-labelled_false": (
        ("flash.display::MovieClip", "instance", "method", ("play",)),
    ),
    "flashvm_swf9_Player9Host_false": (
        ("flash.system::ApplicationDomain", "instance", "constructor", ("ApplicationDomain",)),
        ("flash.system::ApplicationDomain", "instance", "get", ("parentDomain",)),
        ("flash.system::ApplicationDomain", "instance", "method", ("getDefinition", "hasDefinition")),
        ("flash.system::ApplicationDomain", "static", "get", ("currentDomain",)),
        ("flash.system::LoaderContext", "instance", "constructor", ("LoaderContext",)),
        ("flash.system::LoaderContext", "instance", "slot", ("applicationDomain", "checkPolicyFile", "securityDomain")),
        ("flash.system::System", "static", "method", ("gc",)),
    ),
    "flashvm_swf9_Player9Library_false": (
        ("flash.accessibility::AccessibilityProperties", "instance", "constructor", ("AccessibilityProperties",)),
        ("flash.accessibility::AccessibilityProperties", "instance", "slot", ("name", "silent")),
        ("flash.events::AsyncErrorEvent", "instance", "constructor", ("AsyncErrorEvent",)),
        ("flash.events::AsyncErrorEvent", "instance", "method", ("clone",)),
        ("flash.events::AsyncErrorEvent", "instance", "slot", ("error",)),
        ("flash.events::AsyncErrorEvent", "static", "const", ("ASYNC_ERROR",)),
        ("flash.events::ContextMenuEvent", "instance", "constructor", ("ContextMenuEvent",)),
        ("flash.events::ContextMenuEvent", "instance", "get", ("contextMenuOwner", "mouseTarget")),
        ("flash.events::ContextMenuEvent", "instance", "method", ("clone",)),
        ("flash.events::ContextMenuEvent", "instance", "set", ("contextMenuOwner",)),
        ("flash.events::ContextMenuEvent", "static", "const", ("MENU_ITEM_SELECT",)),
        ("flash.events::IMEEvent", "instance", "constructor", ("IMEEvent",)),
        ("flash.events::IMEEvent", "instance", "method", ("clone",)),
        ("flash.events::IMEEvent", "static", "const", ("IME_COMPOSITION",)),
        ("flash.events::NetFilterEvent", "instance", "constructor", ("NetFilterEvent",)),
        ("flash.events::NetFilterEvent", "instance", "method", ("clone", "toString")),
        ("flash.events::NetFilterEvent", "instance", "slot", ("data", "header")),
        ("flash.events::NetStatusEvent", "instance", "constructor", ("NetStatusEvent",)),
        ("flash.events::NetStatusEvent", "instance", "get", ("info",)),
        ("flash.events::NetStatusEvent", "instance", "method", ("clone",)),
        ("flash.events::SyncEvent", "instance", "constructor", ("SyncEvent",)),
        ("flash.events::SyncEvent", "instance", "get", ("changeList",)),
        ("flash.events::SyncEvent", "instance", "method", ("clone",)),
        ("flash.events::TextEvent", "instance", "get", ("text",)),
        ("flash.media::ID3Info", "instance", "constructor", ("ID3Info",)),
        ("flash.media::ID3Info", "instance", "slot", ("album", "artist")),
        ("flash.media::SoundLoaderContext", "instance", "constructor", ("SoundLoaderContext",)),
        ("flash.media::SoundLoaderContext", "instance", "slot", ("bufferTime", "checkPolicyFile")),
        ("flash.media::SoundTransform", "instance", "constructor", ("SoundTransform",)),
        ("flash.media::SoundTransform", "instance", "get", ("volume", "pan", "leftToLeft", "leftToRight", "rightToRight")),
        ("flash.media::SoundTransform", "instance", "set", ("pan", "leftToRight")),
        ("flash.net::FileFilter", "instance", "constructor", ("FileFilter",)),
        ("flash.net::FileFilter", "instance", "get", ("extension", "macType")),
        ("flash.net::URLRequestHeader", "instance", "constructor", ("URLRequestHeader",)),
        ("flash.net::URLRequestHeader", "instance", "slot", ("name", "value")),
        ("flash.net::URLVariables", "instance", "constructor", ("URLVariables",)),
        ("flash.net::URLVariables", "instance", "method", ("decode", "toString")),
        ("flash.printing::PrintJobOptions", "instance", "constructor", ("PrintJobOptions",)),
        ("flash.printing::PrintJobOptions", "instance", "slot", ("printAsBitmap",)),
        ("flash.printing::PrintJobOrientation", "static", "const", ("LANDSCAPE", "PORTRAIT")),
        ("flash.text::CSMSettings", "instance", "constructor", ("CSMSettings",)),
        ("flash.text::CSMSettings", "instance", "slot", ("fontSize", "insideCutoff", "outsideCutoff")),
        ("flash.text::TextExtent", "instance", "constructor", ("TextExtent",)),
        ("flash.text::TextExtent", "instance", "slot", ("descent", "textFieldHeight", "width")),
        ("flash.text::TextLineMetrics", "instance", "constructor", ("TextLineMetrics",)),
        ("flash.text::TextLineMetrics", "instance", "slot", ("ascent", "leading", "width", "x")),
        ("flash.text::TextRun", "instance", "constructor", ("TextRun",)),
        ("flash.text::TextRun", "instance", "slot", ("beginIndex", "endIndex", "textFormat")),
        ("flash.ui::ContextMenuBuiltInItems", "instance", "constructor", ("ContextMenuBuiltInItems",)),
        ("flash.ui::ContextMenuBuiltInItems", "instance", "method", ("clone",)),
        ("flash.ui::ContextMenuBuiltInItems", "instance", "slot", ("print", "zoom")),
        ("flash.ui::ContextMenuItem", "instance", "constructor", ("ContextMenuItem",)),
        ("flash.ui::ContextMenuItem", "instance", "get", ("caption", "enabled", "separatorBefore", "visible")),
        ("flash.ui::ContextMenuItem", "instance", "method", ("clone",)),
    ),
    "flashvm_swf9_Player9MediaAMF-text_false": (
        ("flash.display::DisplayObject", "instance", "get", ("height", "parent", "width")),
        ("flash.display::DisplayObjectContainer", "instance", "get", ("textSnapshot",)),
        ("flash.media::Video", "instance", "get", ("deblocking", "smoothing")),
        ("flash.media::Video", "instance", "set", ("deblocking", "smoothing")),
        ("flash.net::ObjectEncoding", "static", "get", ("dynamicPropertyWriter",)),
        ("flash.net::ObjectEncoding", "static", "set", ("dynamicPropertyWriter",)),
        ("flash.text::StaticText", "instance", "get", ("text",)),
        ("flash.text::TextSnapshot", "instance", "get", ("charCount",)),
        ("flash.text::TextSnapshot", "instance", "method",
         ("findText", "getSelected", "getSelectedText", "getText", "setSelected")),
        ("flash.utils::ByteArray", "instance", "method", ("readObject", "readUTF", "writeObject", "writeUTF")),
    ),
    "flashvm_swf9_Player9Services_false": (
        ("flash.utils::Dictionary", "instance", "constructor", ("Dictionary",)),
        ("flash.xml::XMLDocument", "instance", "constructor", ("XMLDocument",)),
        ("flash.xml::XMLDocument", "instance", "method", ("parseXML",)),
        ("flash.xml::XMLDocument", "instance", "slot", ("idMap", "ignoreWhite")),
        ("flash.xml::XMLNode", "instance", "constructor", ("XMLNode",)),
        ("flash.xml::XMLNode", "instance", "get", ("childNodes",)),
        ("flash.xml::XMLNode", "instance", "method", ("appendChild", "cloneNode", "toString")),
        ("flash.xml::XMLNode", "instance", "slot", ("firstChild", "nodeName", "parentNode")),
        ("flash.text::StyleSheet", "instance", "constructor", ("StyleSheet",)),
        ("flash.text::StyleSheet", "instance", "method", ("getStyle", "parseCSS")),
        ("flash.text::StyleSheet", "instance", "get", ("styleNames",)),
        ("flash.net::NetConnection", "instance", "get", ("connected",)),
        ("flash.net::NetStream", "instance", "get", ("bufferTime", "time")),
        ("flash.net::NetStream", "instance", "set", ("bufferTime",)),
        ("flash.net::LocalConnection", "instance", "get", ("domain",)),
        ("flash.net::FileReferenceList", "instance", "get", ("fileList",)),
        ("flash.net::URLLoader", "instance", "constructor", ("URLLoader",)),
        ("flash.net::URLLoader", "instance", "method", ("close", "load")),
        ("flash.net::URLLoader", "instance", "slot", ("bytesLoaded", "bytesTotal", "data", "dataFormat")),
        ("flash.net::URLStream", "instance", "constructor", ("URLStream",)),
        ("flash.net::URLStream", "instance", "get", ("bytesAvailable", "connected", "endian")),
        ("flash.net::URLStream", "instance", "method", ("close", "load", "readMultiByte", "readUnsignedInt", "readUnsignedShort")),
        ("flash.net::URLStream", "instance", "set", ("endian",)),
        ("flash.external::ExternalInterface", "static", "get", ("available",)),
        ("flash.media::Camera", "static", "get", ("names",)),
        ("flash.media::Microphone", "static", "get", ("names",)),
        ("flash.media::Sound", "instance", "get", ("bytesLoaded", "length")),
        ("flash.media::Sound", "instance", "method", ("play",)),
    ),
    "flashvm_swf9_Scenes": (
        ("Error", "instance", "get", ("errorID",)),
        ("flash.display::FrameLabel", "instance", "constructor", ("FrameLabel",)),
        ("flash.display::FrameLabel", "instance", "get", ("frame", "name")),
        ("flash.display::MovieClip", "instance", "get", ("currentFrame", "currentLabel", "currentLabels",
                                                        "currentScene", "framesLoaded", "scenes", "totalFrames")),
        ("flash.display::MovieClip", "instance", "method", ("addFrameScript", "gotoAndStop", "nextScene",
                                                           "prevScene", "stop")),
        ("flash.display::Scene", "instance", "get", ("labels", "name", "numFrames")),
    ),
    "flashvm_swf9_RegExp": (
        ("RegExp", "instance", "constructor", ("RegExp",)),
        ("RegExp", "instance", "get", ("dotall", "extended", "global", "ignoreCase", "lastIndex", "multiline", "source")),
        ("RegExp", "instance", "set", ("lastIndex",)),
    ),
    "flashvm_swf9_VideoSizing_false": (
        ("flash.display::DisplayObject", "instance", "set", ("height", "width")),
    ),
}

for case, groups in CORPUS_CASES.items():
    for owner, side, kind, members in groups:
        for member in members:
            REFERENCE_CASES.setdefault((owner, side, kind, member, ""), case)

for dispatcher_method in ("addEventListener", "dispatchEvent", "hasEventListener", "removeEventListener", "willTrigger"):
    REFERENCE_CASES[("flash.events::IEventDispatcher", "instance", "method", dispatcher_method,
                     "flash.events:IEventDispatcher")] = "flashvm_swf9_EventSubclass_false"

# EN: Associate explicitly called methods declared in the AS3 built-in namespace.
# RU: Сопоставить вызванные методы из встроенного пространства имён AS3.
BUILTIN_METHOD_CASES = {
    "flashvm_swf9_Date": (
        ("Date", "instance", ("getDate", "getDay", "getFullYear", "getHours", "getMilliseconds", "getMinutes", "getMonth",
                              "getSeconds", "getTime", "getTimezoneOffset", "getUTCDate", "getUTCDay", "getUTCFullYear",
                              "getUTCHours", "getUTCMilliseconds", "getUTCMinutes", "getUTCMonth", "getUTCSeconds",
                              "setDate", "setFullYear", "setHours", "setMilliseconds", "setMinutes", "setMonth",
                              "setSeconds", "setTime", "setUTCDate", "setUTCFullYear", "setUTCHours", "setUTCMilliseconds",
                              "setUTCMinutes", "setUTCMonth", "setUTCSeconds", "toDateString", "toLocaleDateString",
                              "toString", "toUTCString", "valueOf")),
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

for case, groups in BUILTIN_METHOD_CASES.items():
    for owner, side, members in groups:
        for member in members:
            REFERENCE_CASES[(owner, side, "method", member, "http://adobe.com/AS3/2006/builtin")] = case
