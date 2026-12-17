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
    import flash.events.ProgressEvent;
    import flash.errors.EOFError;
    import flash.errors.IllegalOperationError;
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
    import flash.text.TextFormat;
    import flash.accessibility.AccessibilityImplementation;
    import flash.utils.Dictionary;
    import flash.utils.ByteArray;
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
        private var loader:URLLoader;
        private var stream:URLStream;

        public function Player9ServicesMovie()
        {
            xml();
            storage();
            host();
            diagnostics();
            data();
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
            styleProperties(css);
            registerClassAlias("fixture", Player9ServicesMovie);
            var shape:XML = describeType(this);
            trace("reflect|" + (getClassByAlias("fixture") === Player9ServicesMovie) + "|" +
                shape.@name + "|" + shape.variable[0].@name);
        }

        private function host():void
        {
            var connection:NetConnection = new NetConnection();
            trace("connection initial", connection.connected, connection.uri === null);
            connection.connect(null);
            trace("connection local", connection.connected, connection.uri === "null");
            var stream:NetStream = new NetStream(connection);
            stream.bufferTime = 3;
            trace("stream|" + connection.connected + "|" + stream.bufferTime + "|" + stream.time +
                "|" + (stream is EventDispatcher));
            stream.close();
            connection.close();
            trace("connection closed", connection.connected, connection.uri === null);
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

        // EN: Start both reads in the constructor and verify that load returns before events.
        // RU: Начать оба чтения в конструкторе и проверить возврат load до событий.
        private function data():void
        {
            loader = new URLLoader();
            stream = new URLStream();
            loader.addEventListener(IOErrorEvent.IO_ERROR, ioError);
            stream.addEventListener(IOErrorEvent.IO_ERROR, ioError);
            loader.load(new URLRequest("missing.txt"));
            stream.load(new URLRequest("missing.bin"));
            stream.endian = "littleEndian";
            trace("queued|" + errors + "|" + loader.bytesLoaded + "|" + loader.bytesTotal +
                "|" + stream.connected + "|" + stream.bytesAvailable);
            sendToURL(new URLRequest("missing.txt"));
        }

        // EN: Once both failed requests retire, reuse the URLLoader for query data.
        // RU: После завершения двух запросов с ошибкой повторно использовать URLLoader для формы.
        private function ioError(event:IOErrorEvent):void
        {
            if (++errors == 2)
            {
                trace("data|" + errors + "|" + (loader.data === null) + "|" + loader.dataFormat +
                    "|" + stream.connected + "|" + stream.endian + "|" + stream.bytesAvailable);
                loader.removeEventListener(IOErrorEvent.IO_ERROR, ioError);
                stream.removeEventListener(IOErrorEvent.IO_ERROR, ioError);
                loader.dataFormat = "variables";
                loader.addEventListener(Event.COMPLETE, variables);
                loader.load(new URLRequest("fields.txt"));
            }
        }

        // EN: Keep the buffered-reader coverage and chain an empty text request.
        // RU: Проверить обработчик полного буфера и запрос пустого текста.
        private function variables(event:Event):void
        {
            ++completed;
            trace("variables|" + loader.data.q[0] + "|" + loader.data.q[1] + "|" + loader.bytesLoaded +
                "|" + loader.bytesTotal);
            loader.removeEventListener(Event.COMPLETE, variables);
            loader.addEventListener(Event.COMPLETE, empty);
            loader.dataFormat = "text";
            loader.load(new URLRequest("empty.txt"));
        }

        // EN: The raw provider yields two pieces; read each once as it becomes available.
        // RU: Источник отдаёт две части. Прочитать каждую один раз при поступлении.
        private function empty(event:Event):void
        {
            ++completed;
            trace("empty|" + (loader.data === "") + "|" + loader.bytesLoaded + "|" + loader.bytesTotal);
            loader.removeEventListener(Event.COMPLETE, empty);
            stream.addEventListener(Event.OPEN, streamOpen);
            stream.addEventListener(ProgressEvent.PROGRESS, streamProgress);
            stream.addEventListener(Event.COMPLETE, streamComplete);
            stream.load(new URLRequest("payload.bin"));
        }

        private function streamOpen(event:Event):void
        {
            trace("open|" + stream.connected + "|" + stream.bytesAvailable);
        }

        private function streamProgress(event:ProgressEvent):void
        {
            trace("progress|" + event.bytesLoaded + "|" + event.bytesTotal + "|" + stream.bytesAvailable);
            if (event.bytesLoaded == 2)
            {
                try
                {
                    stream.readUnsignedInt();
                    throw new Error("Unconfirmed URLStream bytes");
                }
                catch (end:EOFError)
                {
                    trace("prefix|" + stream.readUnsignedShort() + "|" + stream.bytesAvailable);
                }
            }
        }

        private function streamComplete(event:Event):void
        {
            trace("loaded|" + (++completed) + "|" + stream.connected + "|" + stream.bytesAvailable);
            if (stream.readMultiByte(2, "iso-8859-1") != "\u0003\u0004" || stream.bytesAvailable != 0)
            {
                throw new Error("URLStream charset");
            }
            stream.removeEventListener(Event.OPEN, streamOpen);
            stream.removeEventListener(ProgressEvent.PROGRESS, streamProgress);
            stream.removeEventListener(Event.COMPLETE, streamComplete);
            stream.addEventListener(ProgressEvent.PROGRESS, cancelStream);
            stream.addEventListener(Event.COMPLETE, unexpected);
            stream.load(new URLRequest("payload.bin"));
        }

        // EN: Cancel during progress, then replace a binary request from its callback.
        // RU: Отменить в обработчике прогресса и заменить бинарный запрос из его обработчика.
        private function cancelStream(event:ProgressEvent):void
        {
            stream.close();
            trace("closed|" + event.bytesLoaded + "|" + stream.connected + "|" + stream.bytesAvailable);
            var interrupted:URLLoader = new URLLoader();
            interrupted.addEventListener(Event.OPEN, interrupt);
            interrupted.addEventListener(Event.COMPLETE, unexpected);
            interrupted.load(new URLRequest("fields.txt"));
            loader.dataFormat = "binary";
            loader.addEventListener(ProgressEvent.PROGRESS, replaceBinary);
            loader.addEventListener(Event.COMPLETE, binaryComplete);
            loader.load(new URLRequest("payload.bin"));
        }

        private function replaceBinary(event:ProgressEvent):void
        {
            trace("replace|" + event.bytesLoaded + "|" + event.bytesTotal + "|" + (loader.data === null));
            loader.removeEventListener(ProgressEvent.PROGRESS, replaceBinary);
            loader.load(new URLRequest("payload.bin"));
        }

        private function binaryComplete(event:Event):void
        {
            var bytes:ByteArray = ByteArray(loader.data);
            trace("binary|" + (++completed) + "|" + loader.bytesLoaded + "|" + loader.bytesTotal +
                "|" + bytes.length + "|" + bytes.readInt());
            legacy = new Loader();
            legacy.contentLoaderInfo.addEventListener(Event.COMPLETE, legacyLoaded);
            legacy.load(new URLRequest("legacy.swf"));
        }

        private function unexpected(event:Event):void
        {
            throw new Error("Cancelled URL request completed");
        }

        private function interrupt(event:Event):void
        {
            var interrupted:URLLoader = URLLoader(event.currentTarget);
            interrupted.close();
            trace("interrupted|" + (interrupted.data === null) + "|" + completed);
        }

        // EN: Observe the loaded AVM1 movie and reuse the cancelled stream for typed records.
        // RU: Проверить фильм AVM1 и повторно использовать отменённый поток для типизированных записей.
        private function legacyLoaded(event:Event):void
        {
            trace("legacy|" + (legacy.content is AVM1Movie) + "|" +
                (getDefinitionByName("flash.display::MorphShape") === MorphShape));
            var imported:AVM1Movie = AVM1Movie(legacy.content);
            try
            {
                imported.call("missing", 42);
            }
            catch (callError:IllegalOperationError)
            {
                trace("legacy call", callError.errorID);
            }
            var invoked:Boolean = false;
            try
            {
                imported.addCallback("probe", function():void { invoked = true; });
            }
            catch (callbackError:IllegalOperationError)
            {
                trace("legacy callback", callbackError.errorID, invoked);
            }
            stream.removeEventListener(ProgressEvent.PROGRESS, cancelStream);
            stream.removeEventListener(Event.COMPLETE, unexpected);
            stream.addEventListener(Event.COMPLETE, typedStream);
            stream.endian = "bigEndian";
            stream.objectEncoding = 0;
            stream.load(new URLRequest("typed.bin"));
        }


        private function styleProperties(css:StyleSheet):void
        {
            var authored:Object = {color:"#123456", fontSize:"19px", fontStyle:"italic", fontWeight:"bold",
                marginLeft:"-5px", marginRight:"8px", fontFamily:"sans-serif, Arial", textDecoration:"underline",
                display:"inline", textAlign:"center", leading:"5.9", textIndent:"-3.1", kerning:"true",
                letterSpacing:"2.5"};
            css.setStyle(".ExTrA", authored);
            authored.color = "black";
            var style:Object = css.getStyle(".EXTRA");
            trace("style copy", css.styleNames.length, style.color, style.fontSize);
            var format:TextFormat = css.transform(style);
            trace("style transform", format.color, format.size, format.font, format.italic, format.bold,
                format.underline, format.align, format.leftMargin, format.rightMargin, format.display,
                format.leading, format.indent, format.kerning, format.letterSpacing);
            format = css.transform({color:"#abc", fontSize:"-12", fontFamily:"mono", fontWeight:"normal",
                textDecoration:"none", leading:"-4", marginRight:"bad", letterSpacing:"bad"});
            trace("style numeric", format.color, format.size, format.font, format.bold, format.underline,
                format.display, format.leading, format.rightMargin, isNaN(Number(format.letterSpacing)),
                format.kerning, css.transform(null) === null);
            try
            {
                css.transform({textAlign:"LEFT"});
            }
            catch (e:ArgumentError)
            {
                trace("style option", e.errorID);
            }
            try
            {
                css.setStyle(".extra", {textAlign:"bad"});
            }
            catch (e:ArgumentError)
            {
                trace("style stored", e.errorID, css.getStyle(".extra").textAlign);
            }
            css.setStyle(".extra", null);
            trace("style empty", css.styleNames.length, css.getStyle(".extra").color === undefined);
            try
            {
                css.setStyle(null, {});
            }
            catch (e:TypeError)
            {
                trace("style selector", e.errorID);
            }
            css.clear();
            trace("style clear", css.styleNames.length, css.getStyle("p") !== null, css.getStyle("p").fontSize === undefined);
        }


        // EN: Decode the typed file using the stream's retained endian and AMF settings.
        // RU: Прочитать типизированный файл с сохранённым порядком байтов и настройками AMF.
        private function typedStream(event:Event):void
        {
            trace("typed numbers", stream.objectEncoding, stream.readBoolean(), stream.readByte(),
                stream.readUnsignedByte(), stream.readShort(), stream.readInt(), stream.readFloat(), stream.readDouble());
            trace("typed strings", stream.readUTF(), stream.readUTFBytes(2));
            var dest:ByteArray = new ByteArray();
            dest.writeByte(0x55);
            stream.readBytes(dest, 1, 2);
            dest.position = 0;
            trace("typed copy", dest.length, dest.readUnsignedByte(), dest.readUnsignedByte(), dest.readUnsignedByte());
            var amf0:* = stream.readObject();
            stream.objectEncoding = 3;
            trace("typed AMF", amf0, stream.readObject(), stream.objectEncoding, stream.bytesAvailable);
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
            checkAccessibility(accessibility);
            trace("sound|" + sound.length + "|" + sound.bytesLoaded + "|" + (sound.play() === null));
        }

        // EN: Check all base accessibility results and the two required override diagnostics.
        // RU: Сверить результаты базовых методов и две ошибки обязательного переопределения.
        private function checkAccessibility(base:AccessibilityImplementation):void
        {
            trace("accessibility defaults", base.get_accName(0) === null, base.get_accValue(1) === null,
                base.get_accDefaultAction(1) === null, base.get_accSelection() === null, base.getChildIDArray() === null,
                base.accLocation(0) === null, base.get_accFocus(), base.isLabeledBy(null));
            base.accDoDefaultAction(1);
            base.accSelect(1, 0);
            trace("accessibility action", base.errno, base.stub);
            try
            {
                base.get_accRole(1);
            }
            catch (roleError:Error)
            {
                trace("accessibility role", roleError.errorID);
            }
            try
            {
                base.get_accState(1);
            }
            catch (stateError:Error)
            {
                trace("accessibility state", stateError.errorID);
            }
        }


        private function noop():void
        {
        }
    }
}
