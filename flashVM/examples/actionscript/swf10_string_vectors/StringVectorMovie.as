// Copyright (c) 2026 bhgv
// EN: Exact String vector types and AMF3 object-vector wire aliases.
// RU: Точные типы векторов String и псевдонимы объектных Vector в AMF3.
package
{
    import flash.display.MovieClip;
    import flash.net.registerClassAlias;
    import flash.utils.ByteArray;
    import flash.utils.getQualifiedClassName;


    // EN: Verify native storage, type application, mutation, and serialization.
    // RU: Проверить нативное хранилище, применение типов, изменение и сериализацию.
    public final class StringVectorMovie extends MovieClip
    {
        private var retained:Vector.<Vector.<String>>; // EN: GC roots. RU: Корни GC.


        // EN: Render an exact byte sequence independently of object decoding.
        // RU: Вывести точные байты независимо от декодирования объектов.
        private function wire(bytes:ByteArray):String
        {
            var result:String = "";
            bytes.position = 0;
            while (bytes.bytesAvailable > 0)
            {
                if (result != "")
                {
                    result += ",";
                }
                result += bytes.readUnsignedByte();
            }
            bytes.position = 0;
            return result;
        }


        // EN: The document constructor runs the complete test once.
        // RU: Конструктор документа выполняет полный тест один раз.
        public function StringVectorMovie()
        {
            super();
            stop();
            var strings:Vector.<String> = new Vector.<String>(2);
            trace("default", strings.length, strings[0] === null, strings[1] === null);
            var dynamicValue:* = strings;
            dynamicValue[0] = 12;
            strings[1] = "тест";
            // EN: The pinned ASC declares two fromCharCode traits; resolve the native class at runtime.
            // RU: Закреплённый ASC объявляет два fromCharCode; разрешить нативный класс во время исполнения.
            var stringClass:* = String;
            strings.push(stringClass.fromCharCode(65, 0, 66));
            trace("coerce", strings[0], strings[1], strings[2].length,
                strings[2].charCodeAt(1));

            var copy:Vector.<String> = strings.slice(0, 2);
            copy[0] = "changed";
            trace("slice", strings[0], copy.join("|"), copy is Vector.<String>,
                copy is Vector.<Object>);
            var converted:Vector.<String> = Vector.<String>([7, null, "word"]);
            trace("convert", converted[0], converted[1] === null, converted.pop());
            retained = new Vector.<Vector.<String>>(2);
            retained[0] = strings;
            trace("nested", retained[1] === null, retained[0] === strings,
                retained is Vector.<Vector.<String>>);
            trace("name", getQualifiedClassName(strings), getQualifiedClassName(retained));

            // EN: Fixed reference-vector slots are writable; the length is not.
            // RU: Ячейки фиксированного ссылочного Vector меняются, длина — нет.
            var fixed:Vector.<String> = new Vector.<String>(2, true);
            fixed[0] = "x";
            var caught:Boolean = false;
            try
            {
                fixed.push("y");
            }
            catch (error:RangeError)
            {
                caught = true;
            }
            trace("fixed", caught, fixed.length, fixed[0], fixed[1] === null);

            // EN: Without an alias the wire has no String type name.
            // RU: Без псевдонима в потоке нет имени типа String.
            var bytes:ByteArray = new ByteArray();
            bytes.writeObject(fixed);
            trace("wire anonymous", wire(bytes));
            var obj:Object = bytes.readObject();
            trace("anonymous", obj is Vector.<Object>, obj[0], obj.fixed);

            // EN: A registered alias enables exact String-vector reconstruction.
            // RU: Зарегистрированный псевдоним позволяет восстановить тип String.
            registerClassAlias("text", String);
            bytes = new ByteArray();
            bytes.writeObject(fixed);
            trace("wire alias", wire(bytes));
            var decoded:Vector.<String> = bytes.readObject() as Vector.<String>;
            trace("alias", decoded !== null, decoded[0], decoded[1] === null, decoded.fixed);
            bytes = new ByteArray();
            bytes.writeObject([fixed, fixed]);
            bytes.position = 0;
            var graph:Array = bytes.readObject() as Array;
            trace("identity", graph[0] === graph[1], graph[0] !== fixed,
                graph[0] is Vector.<String>);
        }
    }
}
