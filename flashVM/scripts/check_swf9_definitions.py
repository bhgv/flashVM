#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Measure Flash Player 9 catalogue lookup in a real AVM2 movie.
# RU: Проверить поиск определений каталога Flash Player 9 в настоящем фильме AVM2.
import argparse
import csv
import json
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree
from zipfile import ZipFile
import zlib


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
}


# EN: Associate declarations with the named CTest corpus cases that exercise them.
# RU: Сопоставить объявления с именованными проверками корпуса CTest, в которых они используются.
CORPUS_CASES = {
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
    "flashvm_swf9_DispatcherTarget_false": (
        ("flash.events::Event", "instance", "constructor", ("Event",)),
        ("flash.events::Event", "instance", "get", ("currentTarget", "eventPhase", "target")),
        ("flash.events::Event", "instance", "method", ("isDefaultPrevented", "preventDefault")),
        ("flash.events::EventDispatcher", "instance", "constructor", ("EventDispatcher",)),
        ("flash.events::EventDispatcher", "instance", "method",
         ("addEventListener", "dispatchEvent", "hasEventListener", "willTrigger")),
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
    "flashvm_swf9_GeometryMethods_false": (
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
        ("flash.net::URLLoader", "instance", "slot", ("bytesLoaded", "data", "dataFormat")),
        ("flash.net::URLStream", "instance", "constructor", ("URLStream",)),
        ("flash.net::URLStream", "instance", "get", ("bytesAvailable", "connected", "endian")),
        ("flash.net::URLStream", "instance", "method", ("load", "readMultiByte", "readUnsignedShort")),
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
    "flashvm_swf9_VideoSizing_false": (
        ("flash.display::DisplayObject", "instance", "set", ("height", "width")),
    ),
}

for case, groups in CORPUS_CASES.items():
    for owner, side, kind, members in groups:
        for member in members:
            REFERENCE_CASES.setdefault((owner, side, kind, member, ""), case)

# EN: Associate explicitly called methods declared in the AS3 built-in namespace.
# RU: Сопоставить вызванные методы из встроенного пространства имён AS3.
BUILTIN_METHOD_CASES = {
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


# EN: Read qualified definition names in stable order from the supplied SDK catalogue.
# RU: Прочитать полные имена определений из каталога SDK в устойчивом порядке.
def definitions(playerglobal):
    with ZipFile(playerglobal) as library:
        catalogue = ElementTree.fromstring(library.read("catalog.xml"))
    names = {node.attrib["id"].replace(":", "::", 1) for node in catalogue.iter()
             if node.tag.rsplit("}", 1)[-1] == "def"}
    if not names:
        raise ValueError("The supplied playerglobal.swc has no catalogue definitions")
    return sorted(names)


# EN: Write and compile the lookup fixture using the supplied SWC and Flex compiler.
# RU: Записать и собрать проверку поиска с указанными SWC и компилятором Flex.
def compile_movie(work, mxmlc, playerglobal, names):
    source = work / "Player9Definitions.as"
    source.write_text("""package {
    import flash.display.Sprite;
    import flash.utils.getDefinitionByName;

    public class Player9Definitions extends Sprite {
        public function Player9Definitions() {
            var names:Array = %s;
            for each (var name:String in names) {
                try {
                    getDefinitionByName(name);
                    trace(name + "|resolved");
                } catch (error:ReferenceError) {
                    if (error.errorID != 1065) {
                        throw error;
                    }
                    trace(name + "|missing");
                }
            }
        }
    }
}
""" % json.dumps(names, ensure_ascii=True), encoding="ascii")
    config = work / "flex-config.xml"
    config.write_text('<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n', encoding="ascii")
    movie = source.with_suffix(".swf")
    subprocess.run((mxmlc, "-load-config=" + str(config), "-compiler.external-library-path=" + str(playerglobal),
                    "-target-player=9.0.0", "-swf-version=9", "-compiler.omit-trace-statements=false",
                    "-output=" + str(movie), source), check=True, stdout=subprocess.DEVNULL, timeout=90)
    return movie


# EN: Compare lookup traces between the reference runner and both FlashVM engines.
# RU: Сравнить трассы поиска контрольного запуска и обоих движков FlashVM.
def check(work, args, names):
    movie = compile_movie(work, args.mxmlc, args.playerglobal, names)
    output = subprocess.check_output((args.runner, "--timeline", "1", movie), text=True, timeout=30)
    rows = [line.split("|") for line in output.splitlines()]
    if any(len(row) != 2 or row[1] not in ("resolved", "missing") for row in rows) or (
            [row[0] for row in rows] != names):
        raise RuntimeError("The movie did not report every catalogue definition once, in order")
    trace = work / "lookup.txt"
    trace.write_text(output, encoding="utf-8")
    subprocess.run((args.playback, trace, movie), check=True, timeout=30)
    return rows


# EN: Extract the ABC tags from the supplied SDK movie without running it.
# RU: Извлечь теги ABC из фильма SDK без выполнения кода.
def catalogue_blocks(playerglobal):
    with ZipFile(playerglobal) as library:
        movie = library.read("library.swf")
    if len(movie) < 8 or movie[:3] not in (b"FWS", b"CWS") or movie[3] != 9:
        raise ValueError("Expected a SWF 9 library in playerglobal.swc")
    size = struct.unpack_from("<I", movie, 4)[0]
    if size < 9:
        raise ValueError("Invalid Player 9 library size")
    payload = movie[8:]
    if movie[:3] == b"CWS":
        decoder = zlib.decompressobj()
        payload = decoder.decompress(payload, size - 7)
        if not decoder.eof or decoder.unused_data:
            raise ValueError("Invalid compressed Player 9 library")
    if len(payload) != size - 8:
        raise ValueError("Player 9 library length does not match the SWF header")
    offset = (5 + 4 * (payload[0] >> 3) + 7) // 8 + 4
    while offset + 2 <= len(payload):
        header = struct.unpack_from("<H", payload, offset)[0]
        offset += 2
        tag, length = header >> 6, header & 63
        if length == 63:
            length = struct.unpack_from("<I", payload, offset)[0]
            offset += 4
        end = offset + length
        if end > len(payload):
            raise ValueError("Truncated Player 9 library tag")
        if tag == 0 and not length and end == len(payload):
            return
        if tag in (72, 82):
            start = offset if tag == 72 else payload.index(b"\0", offset + 4, end) + 1
            yield payload[start:end]
        offset = end
    raise ValueError("Player 9 library does not end with an End tag")


# EN: Generate the member inventory and leave behaviour unverified by default.
# RU: Сформировать список членов с непроверенным поведением по умолчанию.
def write_matrix(work, args, definitions):
    files = []
    for index, block in enumerate(catalogue_blocks(args.playerglobal)):
        name = f"{index}.abc"
        (work / name).write_bytes(block)
        files.append(name)
    if not files:
        raise ValueError("Player 9 library contains no ABC tags")
    output = subprocess.check_output((args.members, *files), cwd=work, encoding="utf-8", timeout=30)
    members = tuple(tuple(row.split("\t")) for row in output.splitlines())
    if any(len(row) != 5 or not row[0] or not row[3] for row in members):
        raise ValueError("Invalid member records from the Player 9 library")
    lookup = dict(definitions)
    rows = {row for row in members if row[0] in lookup}
    if not rows:
        raise ValueError("None of the Player 9 library members match the catalogue")
    missing = REFERENCE_CASES.keys() - rows
    if missing:
        raise ValueError(f"Reference cases for absent Player 9 declarations: {sorted(missing)}")
    with args.matrix.open("w", encoding="utf-8", newline="") as matrix:
        writer = csv.writer(matrix, delimiter="\t", lineterminator="\n")
        writer.writerow(("definition", "side", "kind", "member", "namespace", "lookup", "reference_case"))
        for name, result in definitions:
            writer.writerow((name, "", "definition", "", "", result, "unverified"))
        for row in sorted(rows):
            writer.writerow((*row, lookup[row[0]], REFERENCE_CASES.get(row, "unverified")))
    print(f"{len(rows)} statically declared members and constructors from "
          f"{len({row[0] for row in rows})} definitions; {len(REFERENCE_CASES)} linked to test cases")


# EN: Print checked lookup results. A resolved definition alone says nothing about its members.
# RU: Напечатать результаты поиска определений. Члены найденного определения здесь не проверяются.
def main():
    parser = argparse.ArgumentParser(description="Check lookup for every Player 9 catalogue definition")
    for path in ("mxmlc", "playerglobal", "runner", "playback"):
        parser.add_argument("--" + path, type=lambda value: Path(value).resolve(), required=True)
    for path in ("members", "matrix"):
        parser.add_argument("--" + path, type=lambda value: Path(value).resolve())
    parser.add_argument("--require-all", action="store_true", help="Fail if any SDK definition is unavailable")
    args = parser.parse_args()
    if bool(args.members) != bool(args.matrix):
        parser.error("--members and --matrix must be supplied together")
    names = definitions(args.playerglobal)
    with TemporaryDirectory(prefix="swf9-definitions-") as work:
        rows = check(Path(work), args, names)
        if args.matrix:
            write_matrix(Path(work), args, rows)
    for name, result in rows:
        print(f"{name}\t{result}")
    resolved = sum(result == "resolved" for _, result in rows)
    print(f"{resolved} resolved, {len(rows) - resolved} missing, {len(rows)} catalogue definitions")
    if args.require_all and resolved != len(rows):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
