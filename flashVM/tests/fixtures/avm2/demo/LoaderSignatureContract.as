// Copyright (c) 2026 bhgv
// EN: Publish the interface that is implemented across independently loaded movies.
// RU: Опубликовать интерфейс, реализуемый в независимо загруженных фильмах.
package demo
{
    public interface LoaderSignatureContract
    {
        // EN: Accept and return the same declared root value. / RU: Принять и вернуть значение корневого класса.
        function retainSignature(value:LoaderSignatureValue):LoaderSignatureValue;

        // EN: Read the stored contract value. / RU: Прочитать сохранённое значение контракта.
        function get contractValue():int;

        // EN: Replace the stored value. / RU: Заменить сохранённое значение.
        function set contractValue(value:int):void;
    }
}
