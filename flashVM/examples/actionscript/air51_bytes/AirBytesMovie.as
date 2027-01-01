/* Copyright (c) 2027 bhgv
 * EN: Overwrite two bytes of a binary packet in an AIR 51 movie.
 * RU: Перезаписать два байта двоичного пакета в фильме AIR 51.
 */
package
{
    import flash.display.Sprite;
    import flash.utils.ByteArray;


    public final class AirBytesMovie extends Sprite
    {


        // EN: Show the wire representation before and after the edit.
        // RU: Показать представление данных до и после изменения.
        public function AirBytesMovie()
        {
            var bytes:ByteArray = ByteArray.createFromHexString("00FF8041");
            trace(bytes.toBase64());
            bytes.position = 1;
            trace(bytes.writeBase64("AQI="));
            trace(bytes.toHexString());
            var prefix:String = bytes.toHexString();
            trace(prefix.startsWith("0001"));
            trace(prefix.endsWith("41"));
        }
    }
}
