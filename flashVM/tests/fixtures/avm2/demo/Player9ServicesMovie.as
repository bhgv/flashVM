// Copyright (c) 2026 bhgv
// EN: Exercise Player 9 shared services, XML, CSS, dictionary and data I/O.
// RU: Проверить общие службы Player 9, XML, CSS, словарь и загрузку данных.
package demo
{
    import flash.display.AVM1Movie;
    import flash.display.Loader;
    import flash.display.MorphShape;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.events.IOErrorEvent;
    import flash.external.ExternalInterface;
    import flash.media.Camera;
    import flash.media.Microphone;
    import flash.media.Sound;
    import flash.media.SoundMixer;
    import flash.net.FileReference;
    import flash.net.FileReferenceList;
    import flash.net.LocalConnection;
    import flash.net.NetConnection;
    import flash.net.NetStream;
    import flash.net.Responder;
    import flash.net.SharedObject;
    import flash.net.URLLoader;
    import flash.net.URLRequest;
    import flash.net.URLStream;
    import flash.net.XMLSocket;
    import flash.net.getClassByAlias;
    import flash.net.registerClassAlias;
    import flash.net.sendToURL;
    import flash.system.Security;
    import flash.system.IME;
    import flash.system.System;
    import flash.text.StyleSheet;
    import flash.accessibility.AccessibilityImplementation;
    import flash.utils.Dictionary;
    import flash.utils.clearTimeout;
    import flash.utils.describeType;
    import flash.utils.getDefinitionByName;
    import flash.xml.XMLDocument;
    import flash.xml.XMLNode;

    public class Player9ServicesMovie extends MovieClip
    {
        public var labelled:String = "sample";
        private var errors:int;
        private var completed:int;
        private var entries:int;
        private var legacy:Loader;

        public function Player9ServicesMovie()
        {
            xml();
            storage();
            host();
            data();
            diagnostics();
            legacy = new Loader();
            legacy.contentLoaderInfo.addEventListener(Event.COMPLETE, legacyLoaded);
            legacy.load(new URLRequest("legacy.swf"));
        }

        private function xml():void
        {
            var root:XMLDocument = new XMLDocument("<root><leaf>hi</leaf></root>");
            var child:XMLNode = root.firstChild.firstChild;
            var copy:XMLNode = child.cloneNode(true);
            copy.appendChild(new XMLNode(3, "!"));
            trace("xml-tree|" + (root is XMLNode) + "|" + child.parentNode.nodeName + "|" +
                copy.toString() + "|" + child.toString());
            root.ignoreWhite = true;
            root.parseXML("<root> <id id='match'/> </root>");
            trace("xml-parse|" + root.firstChild.childNodes.length + "|" + root.idMap.match.nodeName);
            var Parser:Class = getDefinitionByName("flash.xml::XMLParser") as Class;
            var parser:Object = new Parser();
            var Tag:Class = getDefinitionByName("flash.xml::XMLTag") as Class;
            var tag:Object = new Tag();
            parser.startParse("<a q='1'>hi</a><z/>", false);
            var first:int = parser.getNext(tag);
            var opening:String = tag.type + ":" + tag.value + ":" + tag.attrs.q;
            parser.getNext(tag);
            var body:String = tag.type + ":" + tag.value;
            parser.getNext(tag);
            var closing:String = tag.type + ":" + tag.value;
            parser.getNext(tag);
            trace("xml-tokens|" + first + "|" + opening + "|" + body + "|" + closing + "|" + tag.empty +
                "|" + parser.getNext(tag));
        }

        private function storage():void
        {
            var a:Object = {};
            var b:Object = {};
            var d:Dictionary = new Dictionary();
            d[a] = "first";
            d[b] = "second";
            d[123] = "number";
            d["123"] = "string";
            d.named = "name";
            var n:int = 0;
            for (var key:* in d)
            {
                if (key === a || key === b)
                    ++n;
            }
            delete d[a];
            trace("dictionary|" + (a in d) + "|" + (b in d) + "|" + d[b] + "|" +
                d[123] + "|" + d["123"] + "|" + d.named + "|" + n);
            var weak:Dictionary = new Dictionary(true);
            var weakKey:Object = {};
            weak[weakKey] = 9;
            var pinned:int = weak[weakKey];
            weakKey = null;
            System.gc();
            n = 0;
            for (key in weak)
                ++n;
            trace("weak|" + pinned + "|" + n);

            var css:StyleSheet = new StyleSheet();
            css.parseCSS("p, .title { color: #ff0000; font-size: 15; }");
            var style:Object = css.getStyle(".TITLE");
            style.color = "black";
            trace("styles|" + css.styleNames.length + "|" + css.getStyle(".title").color + "|" +
                css.getStyle("p").fontSize + "|" + (css is EventDispatcher));
            css.parseCSS(".title, p { font-family: \"A/*B*/C;D\"; } /* rule */ .title { color: #0000ff; }");
            var title:Object = css.getStyle(".title");
            var paragraph:Object = css.getStyle("p");
            trace("style-merge|" + css.styleNames.length + "|" + title.color + "|" + title.fontSize + "|" +
                paragraph.color + "|" + paragraph.fontSize + "|" +
                (title.fontFamily.indexOf("/*B*/C;D") >= 0) + "|" + (title.fontFamily === paragraph.fontFamily));
            registerClassAlias("fixture", Player9ServicesMovie);
            var shape:XML = describeType(this);
            trace("reflect|" + (getClassByAlias("fixture") === Player9ServicesMovie) + "|" +
                shape.@name + "|" + shape.variable[0].@name);
        }

        private function host():void
        {
            var connection:NetConnection = new NetConnection();
            connection.connect(null);
            var stream:NetStream = new NetStream(connection);
            stream.bufferTime = 3;
            trace("stream|" + connection.connected + "|" + stream.bufferTime + "|" + stream.time +
                "|" + (stream is EventDispatcher));
            stream.close();
            connection.close();
            var local:LocalConnection = new LocalConnection();
            local.connect("player9-services");
            trace("connections|" + (local.domain.length > 0) + "|" + (new XMLSocket() is EventDispatcher) +
                "|" + (new Responder(function(value:Object):void {}) != null));
            local.close();
            var files:FileReferenceList = new FileReferenceList();
            var file:FileReference = new FileReference();
            trace("files|" + (file is EventDispatcher) + "|" + (files.fileList is Array) +
                "|" + (Camera.names is Array) + "|" + (Microphone.names is Array));
            trace("host|" + ExternalInterface.available + "|" + Security.sandboxType +
                "|" + (Security.REMOTE === "remote") + "|" +
                (getDefinitionByName("flash.net::SharedObject") === SharedObject));
            SoundMixer.stopAll();
            trace("mixer|ok");
        }

        private function ioError(event:IOErrorEvent):void
        {
            ++errors;
        }

        private function data():void
        {
            var loader:URLLoader = new URLLoader();
            var stream:URLStream = new URLStream();
            loader.addEventListener(IOErrorEvent.IO_ERROR, ioError);
            stream.addEventListener(IOErrorEvent.IO_ERROR, ioError);
            loader.load(new URLRequest("missing.txt"));
            stream.load(new URLRequest("missing.bin"));
            stream.endian = "littleEndian";
            trace("data|" + errors + "|" + (loader.data === null) + "|" + loader.dataFormat +
                "|" + stream.connected + "|" + stream.endian + "|" + stream.bytesAvailable);
            loader.addEventListener(Event.COMPLETE, complete);
            stream.addEventListener(Event.COMPLETE, complete);
            loader.dataFormat = "variables";
            loader.load(new URLRequest("fields.txt"));
            trace("variables|" + loader.data.q[0] + "|" + loader.data.q[1] + "|" + loader.bytesLoaded);
            loader.dataFormat = "text";
            loader.load(new URLRequest("empty.txt"));
            stream.load(new URLRequest("payload.bin"));
            trace("loaded|" + completed + "|" + (loader.data === "") + "|" + stream.readUnsignedShort() +
                "|" + stream.bytesAvailable);
            if (stream.readMultiByte(2, "iso-8859-1") != "\u0003\u0004" || stream.bytesAvailable != 0)
            {
                throw new Error("URLStream charset");
            }
            var interrupted:URLLoader = new URLLoader();
            interrupted.addEventListener(Event.OPEN, interrupt);
            interrupted.addEventListener(Event.COMPLETE, complete);
            interrupted.load(new URLRequest("fields.txt"));
            trace("interrupted|" + (interrupted.data === null) + "|" + completed);
            sendToURL(new URLRequest("missing.txt"));
        }

        private function interrupt(event:Event):void
        {
            URLLoader(event.currentTarget).close();
        }

        private function legacyLoaded(event:Event):void
        {
            trace("legacy|" + (legacy.content is AVM1Movie) + "|" +
                (getDefinitionByName("flash.display::MorphShape") === MorphShape));
        }

        private function complete(event:Event):void
        {
            ++completed;
        }

        private function entered(file:String, line:int, name:String, argumentDump:String):void
        {
            if (name.length)
                ++entries;
        }

        private function diagnostics():void
        {
            var TraceAPI:Object = getDefinitionByName("flash.trace::Trace");
            TraceAPI.setListener(entered);
            TraceAPI.setLevel(TraceAPI.METHODS, TraceAPI.LISTENER);
            noop();
            var active:Boolean = TraceAPI.getLevel(TraceAPI.LISTENER) === TraceAPI.METHODS;
            TraceAPI.setLevel(TraceAPI.OFF, TraceAPI.LISTENER);
            TraceAPI.setListener(null);
            var profile:Function = getDefinitionByName("flash.profiler::profile") as Function;
            profile(true);
            noop();
            profile(false);
            var debug:Function = getDefinitionByName("flash.debugger::enterDebugger") as Function;
            debug();
            var accessibility:AccessibilityImplementation = new AccessibilityImplementation();
            accessibility.stub = true;
            accessibility.errno = 7;
            var TimerClass:Class = getDefinitionByName("flash.utils::SetIntervalTimer") as Class;
            var timer:Object = new TimerClass(noop, 50, false, []);
            clearTimeout(timer.id);
            var sound:Sound = new Sound();
            trace("diagnostics|" + active + "|" + (entries > 0) + "|" + (TraceAPI.getListener() === null) +
                "|" + accessibility.stub + "|" + accessibility.errno + "|" + (timer.id > 0) + "|" + IME.enabled);
            trace("sound|" + sound.length + "|" + sound.bytesLoaded + "|" + (sound.play() === null));
        }

        private function noop():void
        {
        }
    }
}
