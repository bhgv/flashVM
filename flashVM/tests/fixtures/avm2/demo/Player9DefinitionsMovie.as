/* Copyright (c) 2026 bhgv
 * EN: Check Player 9 constants, native Error types and event payload lifetimes.
 * RU: Проверить константы Player 9, типы Error и время жизни данных событий.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.SWFVersion;
    import flash.errors.*;
    import flash.events.*;
    import flash.net.*;
    import flash.system.IMEConversionMode;
    import flash.system.SecurityPanel;
    import flash.text.*;
    import flash.ui.KeyLocation;
    import flash.utils.*;
    import flash.xml.XMLNodeType;

    public class Player9DefinitionsMovie extends MovieClip
    {
        /* EN: Run the constants, errors and event assertions as a SWF document.
         * RU: Выполнить проверки констант, ошибок и событий из класса документа. */
        public function Player9DefinitionsMovie()
        {
            constants(SWFVersion, "flash.display::SWFVersion",
                {"FLASH1": SWFVersion.FLASH1, "FLASH2": SWFVersion.FLASH2,
                 "FLASH3": SWFVersion.FLASH3, "FLASH4": SWFVersion.FLASH4,
                 "FLASH5": SWFVersion.FLASH5, "FLASH6": SWFVersion.FLASH6,
                 "FLASH7": SWFVersion.FLASH7, "FLASH8": SWFVersion.FLASH8,
                 "FLASH9": SWFVersion.FLASH9},
                [1, 2, 3, 4, 5,
                 6, 7, 8, 9],
                ["FLASH1", "FLASH2", "FLASH3", "FLASH4", "FLASH5", "FLASH6", "FLASH7", "FLASH8", "FLASH9"]);
            constants(URLLoaderDataFormat, "flash.net::URLLoaderDataFormat",
                {"TEXT": URLLoaderDataFormat.TEXT, "BINARY": URLLoaderDataFormat.BINARY,
                 "VARIABLES": URLLoaderDataFormat.VARIABLES},
                ["text", "binary", "variables"],
                ["TEXT", "BINARY", "VARIABLES"]);
            constants(URLRequestMethod, "flash.net::URLRequestMethod",
                {"POST": URLRequestMethod.POST, "GET": URLRequestMethod.GET},
                ["POST", "GET"],
                ["POST", "GET"]);
            constants(SharedObjectFlushStatus, "flash.net::SharedObjectFlushStatus",
                {"FLUSHED": SharedObjectFlushStatus.FLUSHED, "PENDING": SharedObjectFlushStatus.PENDING},
                ["flushed", "pending"],
                ["FLUSHED", "PENDING"]);
            constants(IMEConversionMode, "flash.system::IMEConversionMode",
                {"ALPHANUMERIC_FULL": IMEConversionMode.ALPHANUMERIC_FULL, "ALPHANUMERIC_HALF": IMEConversionMode.ALPHANUMERIC_HALF,
                 "CHINESE": IMEConversionMode.CHINESE, "JAPANESE_HIRAGANA": IMEConversionMode.JAPANESE_HIRAGANA,
                 "JAPANESE_KATAKANA_FULL": IMEConversionMode.JAPANESE_KATAKANA_FULL, "JAPANESE_KATAKANA_HALF": IMEConversionMode.JAPANESE_KATAKANA_HALF,
                 "KOREAN": IMEConversionMode.KOREAN, "UNKNOWN": IMEConversionMode.UNKNOWN},
                ["ALPHANUMERIC_FULL", "ALPHANUMERIC_HALF", "CHINESE", "JAPANESE_HIRAGANA", "JAPANESE_KATAKANA_FULL",
                 "JAPANESE_KATAKANA_HALF", "KOREAN", "UNKNOWN"],
                ["ALPHANUMERIC_FULL", "ALPHANUMERIC_HALF", "CHINESE", "JAPANESE_HIRAGANA", "JAPANESE_KATAKANA_FULL", "JAPANESE_KATAKANA_HALF", "KOREAN", "UNKNOWN"]);
            constants(SecurityPanel, "flash.system::SecurityPanel",
                {"DEFAULT": SecurityPanel.DEFAULT, "PRIVACY": SecurityPanel.PRIVACY,
                 "LOCAL_STORAGE": SecurityPanel.LOCAL_STORAGE, "MICROPHONE": SecurityPanel.MICROPHONE,
                 "CAMERA": SecurityPanel.CAMERA, "DISPLAY": SecurityPanel.DISPLAY,
                 "SETTINGS_MANAGER": SecurityPanel.SETTINGS_MANAGER},
                ["default", "privacy", "localStorage", "microphone", "camera",
                 "display", "settingsManager"],
                ["DEFAULT", "PRIVACY", "LOCAL_STORAGE", "MICROPHONE", "CAMERA", "DISPLAY", "SETTINGS_MANAGER"]);
            constants(AntiAliasType, "flash.text::AntiAliasType",
                {"NORMAL": AntiAliasType.NORMAL, "ADVANCED": AntiAliasType.ADVANCED},
                ["normal", "advanced"],
                ["NORMAL", "ADVANCED"]);
            constants(GridFitType, "flash.text::GridFitType",
                {"NONE": GridFitType.NONE, "PIXEL": GridFitType.PIXEL,
                 "SUBPIXEL": GridFitType.SUBPIXEL},
                ["none", "pixel", "subpixel"],
                ["NONE", "PIXEL", "SUBPIXEL"]);
            constants(TextColorType, "flash.text::TextColorType",
                {"DARK_COLOR": TextColorType.DARK_COLOR, "LIGHT_COLOR": TextColorType.LIGHT_COLOR},
                ["dark", "light"],
                ["DARK_COLOR", "LIGHT_COLOR"]);
            constants(TextDisplayMode, "flash.text::TextDisplayMode",
                {"LCD": TextDisplayMode.LCD, "CRT": TextDisplayMode.CRT,
                 "DEFAULT": TextDisplayMode.DEFAULT},
                ["lcd", "crt", "default"],
                ["LCD", "CRT", "DEFAULT"]);
            constants(TextFormatDisplay, "flash.text::TextFormatDisplay",
                {"INLINE": TextFormatDisplay.INLINE, "BLOCK": TextFormatDisplay.BLOCK},
                ["inline", "block"],
                ["INLINE", "BLOCK"]);
            constants(KeyLocation, "flash.ui::KeyLocation",
                {"STANDARD": KeyLocation.STANDARD, "LEFT": KeyLocation.LEFT,
                 "RIGHT": KeyLocation.RIGHT, "NUM_PAD": KeyLocation.NUM_PAD},
                [0, 1, 2, 3],
                ["STANDARD", "LEFT", "RIGHT", "NUM_PAD"]);
            constants(XMLNodeType, "flash.xml::XMLNodeType",
                {"ELEMENT_NODE": XMLNodeType.ELEMENT_NODE, "TEXT_NODE": XMLNodeType.TEXT_NODE,
                 "CDATA_NODE": XMLNodeType.CDATA_NODE, "PROCESSING_INSTRUCTION_NODE": XMLNodeType.PROCESSING_INSTRUCTION_NODE,
                 "COMMENT_NODE": XMLNodeType.COMMENT_NODE, "DOCUMENT_TYPE_NODE": XMLNodeType.DOCUMENT_TYPE_NODE,
                 "XML_DECLARATION": XMLNodeType.XML_DECLARATION},
                [1, 3, 4, 7, 8,
                 10, 13],
                ["ELEMENT_NODE", "TEXT_NODE", "CDATA_NODE", "PROCESSING_INSTRUCTION_NODE", "COMMENT_NODE", "DOCUMENT_TYPE_NODE", "XML_DECLARATION"]);
            constants(TextEvent, "flash.events::TextEvent",
                {"LINK": TextEvent.LINK, "TEXT_INPUT": TextEvent.TEXT_INPUT},
                ["link", "textInput"],
                ["LINK", "TEXT_INPUT"]);
            constants(ErrorEvent, "flash.events::ErrorEvent",
                {"ERROR": ErrorEvent.ERROR},
                ["error"],
                ["ERROR"]);
            constants(SecurityErrorEvent, "flash.events::SecurityErrorEvent",
                {"SECURITY_ERROR": SecurityErrorEvent.SECURITY_ERROR},
                ["securityError"],
                ["SECURITY_ERROR"]);
            constants(DataEvent, "flash.events::DataEvent",
                {"DATA": DataEvent.DATA, "UPLOAD_COMPLETE_DATA": DataEvent.UPLOAD_COMPLETE_DATA},
                ["data", "uploadCompleteData"],
                ["DATA", "UPLOAD_COMPLETE_DATA"]);
            constants(ActivityEvent, "flash.events::ActivityEvent",
                {"ACTIVITY": ActivityEvent.ACTIVITY},
                ["activity"],
                ["ACTIVITY"]);
            constants(FullScreenEvent, "flash.events::FullScreenEvent",
                {"FULL_SCREEN": FullScreenEvent.FULL_SCREEN},
                ["fullScreen"],
                ["FULL_SCREEN"]);
            constants(HTTPStatusEvent, "flash.events::HTTPStatusEvent",
                {"HTTP_STATUS": HTTPStatusEvent.HTTP_STATUS},
                ["httpStatus"],
                ["HTTP_STATUS"]);
            constants(StatusEvent, "flash.events::StatusEvent",
                {"STATUS": StatusEvent.STATUS},
                ["status"],
                ["STATUS"]);
            constants(IOErrorEvent, "flash.events::IOErrorEvent",
                {"IO_ERROR": IOErrorEvent.IO_ERROR, "NETWORK_ERROR": IOErrorEvent.NETWORK_ERROR,
                 "DISK_ERROR": IOErrorEvent.DISK_ERROR, "VERIFY_ERROR": IOErrorEvent.VERIFY_ERROR},
                ["ioError", "networkError", "diskError", "verifyError"],
                ["IO_ERROR", "NETWORK_ERROR", "DISK_ERROR", "VERIFY_ERROR"]);
            testErrors();
            testEvents();
        }


        /* EN: Exercise both static ABC references and runtime reads by computed key.
         * RU: Проверить прямые ссылки из ABC и чтение по вычисляемому ключу. */
        private function constants(type:Class, name:String, direct:Object, expected:Array, keys:Array):void
        {
            var resolved:Class = getDefinitionByName(name) as Class;
            var equal:Boolean = type === resolved && getQualifiedClassName(type) === name;
            for (var i:int = 0; i < keys.length; ++i)
            {
                var key:String = keys[i];
                equal = equal && direct[key] === expected[i] && resolved[key] === expected[i];
            }
            trace("constants|" + name + "|" + keys.length + "|" + equal);
        }


        /* EN: Construct through real class tokens and check exact type and base.
         * RU: Вызвать реальные классы и проверить точный тип и базу. */
        private function errorType(type:Class, name:String, publicName:String, id:int):void
        {
            var reflected:Class = getDefinitionByName(name) as Class;
            var e:Error = new reflected("problem", id);
            var valid:Boolean = reflected === type && e is type && e.errorID === id &&
                e.name === publicName && e.message === "problem" && e.toString() === publicName + ": problem" &&
                getQualifiedClassName(e) === name && getQualifiedSuperclassName(e) === "Error";
            trace("error|" + name + "|" + valid);
        }


        /* EN: Run the six error constructors and distinguish siblings in catch clauses.
         * RU: Вызвать шесть конструкторов ошибок и различить соседние типы в catch. */
        private function testErrors():void
        {
            errorType(DefinitionError, "DefinitionError", "DefinitionError", 81);
            errorType(UninitializedError, "UninitializedError", "UninitializedError", 82);
            errorType(InvalidSWFError, "flash.errors::InvalidSWFError", "Error", 83);
            errorType(MemoryError, "flash.errors::MemoryError", "Error", 84);
            errorType(ScriptTimeoutError, "flash.errors::ScriptTimeoutError", "Error", 85);
            errorType(StackOverflowError, "flash.errors::StackOverflowError", "Error", 86);
            try
            {
                throw new StackOverflowError("depth", 87);
            }
            catch (wrong:MemoryError)
            {
                trace("wrong catch");
            }
            catch (right:StackOverflowError)
            {
                trace("catch|" + right.message + "|" + right.errorID);
            }
        }


        /* EN: Check defaults, clone, dispatch, coercion and writes on native subclasses.
         * RU: Проверить значения по умолчанию, копирование, доставку и запись полей подклассов. */
        private function testEvents():void
        {
            var text:TextEvent = new TextEvent("customText");
            trace("text-default|" + (text.text === "") + "|" + text.bubbles + "|" + text.cancelable);
            text.text = "a\u0000b";
            var copy:TextEvent = text.clone() as TextEvent;
            trace("text-copy|" + copy.text.length + "|" + (copy.text === text.text) + "|" + copy.type);

            var error:ErrorEvent = new SecurityErrorEvent("customError", true, true, "denied");
            trace("security|" + (error is SecurityErrorEvent) + "|" + (error is TextEvent) + "|" +
                (error.clone() is SecurityErrorEvent) + "|" + getQualifiedSuperclassName(error));
            trace(error.toString());
            var ordinary:ErrorEvent = new ErrorEvent(ErrorEvent.ERROR);
            trace("error-event|" + (ordinary.text === "") + "|" + (ordinary.clone() is ErrorEvent));
            var io:IOErrorEvent = new IOErrorEvent("customIO", false, false, "io");
            trace("io|" + (io is ErrorEvent) + "|" + (io.clone() is IOErrorEvent) + "|" + io.text);

            var event:DataEvent = new DataEvent(DataEvent.DATA, true, true, "first");
            event.data = "second";
            trace("data|" + event.text);
            event.text = "third";
            var source:EventDispatcher = new EventDispatcher();
            var target:EventDispatcher = new EventDispatcher();
            source.addEventListener(DataEvent.DATA, function(value:DataEvent):void
            {
                trace("source|" + value.data + "|" + (value === event));
                value.preventDefault();
            });
            target.addEventListener(DataEvent.DATA, function(value:DataEvent):void
            {
                trace("target|" + value.data + "|" + (value === event) + "|" + value.isDefaultPrevented());
            });
            trace("dispatch|" + source.dispatchEvent(event) + "|" + target.dispatchEvent(event) + "|" + (event.target === source));

            var activity:ActivityEvent = new ActivityEvent(ActivityEvent.ACTIVITY);
            trace("activity-default|" + activity.activating);
            activity.activating = true;
            trace("activity-clone|" + ActivityEvent(activity.clone()).activating);
            var full:FullScreenEvent = new FullScreenEvent(FullScreenEvent.FULL_SCREEN, false, false, true);
            trace("full|" + full.fullScreen + "|" + full.activating + "|" + getQualifiedSuperclassName(full));
            full.activating = true;
            trace("full-copy|" + FullScreenEvent(full.clone()).fullScreen + "|" + FullScreenEvent(full.clone()).activating);

            var http:HTTPStatusEvent = new HTTPStatusEvent(HTTPStatusEvent.HTTP_STATUS, false, false, 206);
            trace("http|" + HTTPStatusEvent(http.clone()).status);
            var any:* = http;
            var locked:Boolean = false;
            try
            {
                any.status = 418;
            }
            catch (error:ReferenceError)
            {
                locked = error.errorID == 1074;
            }
            trace("http-locked|" + locked + "|" + http.status);

            var state:StatusEvent = new StatusEvent(StatusEvent.STATUS, false, true, "changed", "status");
            var key:String = "level";
            any = state;
            any[key] = "warning";
            state.code = "ready";
            trace("status|" + StatusEvent(state.clone()).code + "|" + state.level);
            trace(state.toString());

            any = getDefinitionByName("flash.ui::KeyLocation");
            key = "RIGHT";
            locked = false;
            try
            {
                any[key] = 99;
            }
            catch (error:ReferenceError)
            {
                locked = error.errorID == 1074;
            }
            trace("const-locked|" + locked + "|" + any[key]);
        }
    }
}
