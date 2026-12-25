// Copyright (c) 2026 bhgv
// EN: Round trip constructed Dictionary keys and cyclic references through AMF3 ByteArray.
// RU: Проверить ключи Dictionary и циклические ссылки при преобразовании AMF3 ByteArray.
package
{
    import flash.display.MovieClip;
    import flash.utils.ByteArray;
    import flash.utils.Dictionary;


    // EN: Compile a real SWF 10 Dictionary caller.
    // RU: Скомпилировать реальную программу SWF 10, использующую Dictionary.
    public class DictionaryMovie extends MovieClip
    {


        // EN: Verify identity, wire marker and transactional refusal of a colliding key.
        // RU: Проверить идентичность, маркер и отказ записи совпадающих ключей.
        public function DictionaryMovie()
        {
            super();
            var source:Dictionary = new Dictionary(false);
            var key:Object = {name:"key"};
            source[key] = source;
            source["name"] = key;
            source[123] = 42;
            var bytes:ByteArray = new ByteArray();
            bytes.writeObject(source);
            bytes.position = 0;
            trace("marker", bytes.readUnsignedByte());
            bytes.position = 0;
            var copy:Dictionary = bytes.readObject() as Dictionary;
            trace("identity", copy !== source, copy[copy["name"]] === copy, copy["123"]);
            source["123"] = "distinct";
            var position:uint = bytes.position;
            var length:uint = bytes.length;
            try
            {
                bytes.writeObject(source);
            }
            catch (err:Error)
            {
                trace("collision", err.errorID, bytes.position == position, bytes.length == length, source["123"], source[123]);
            }
        }
    }
}
