// Copyright (c) 2026 bhgv
// EN: Typed numbers and a shared Vector stored in an AMF3 Dictionary.
// RU: Типизированные числа и общий Vector в словаре AMF3.
package // EN: Default document namespace. / RU: Пространство имён документа.
{ // EN: Begin package. / RU: Начало пакета.
    import flash.display.MovieClip; // EN: Base of the compiled movie. / RU: Основа скомпилированного ролика.
    import flash.utils.ByteArray; // EN: Managed AMF3 buffer. / RU: Управляемый буфер AMF3.
    import flash.utils.Dictionary; // EN: Object and String keys. / RU: Ключи объектов и строк.


    // EN: First-frame tutorial; see AVM2_SWF10_CONTAINERS.md.
    // RU: Урок первого кадра; см. AVM2_SWF10_CONTAINERS.ru.md.
    public class TypedDataTutorial extends MovieClip
    { // EN: Begin document class. / RU: Начало класса документа.


        // EN: Build a typed vector and verify aliases in an independently decoded graph.
        // RU: Создать типизированный вектор и проверить ссылки в восстановленном графе.
        public function TypedDataTutorial()
        { // EN: Begin document constructor. / RU: Начало конструктора документа.
            super(); // EN: Initialize MovieClip base. / RU: Инициализировать MovieClip.
            var samples:Vector.<int> = new Vector.<int>(); // EN: Growable int vector. / RU: Растущий вектор int.
            samples.push(3, 1, 2); // EN: Append three integers. / RU: Добавить три целых.
            samples.sort(Array.NUMERIC); // EN: Sort in place using numeric order. / RU: Сортировать на месте по числам.
            var numbers:Vector.<Number> = Vector.<Number>(samples); // EN: Copy and coerce elements. / RU: Копировать с приведением типов.
            numbers[0] = 1.25; // EN: Keep a fractional Number. / RU: Сохранить дробное число.
            trace("typed", samples.join(","), numbers.join(",")); // EN: Compare independent buffers. / RU: Сравнить независимые буферы.
            var source:Dictionary = new Dictionary(false); // EN: Strong keys. / RU: Сильные ключи.
            source["first"] = numbers; // EN: Retain the vector by one key. / RU: Удержать вектор по одному ключу.
            source["alias"] = numbers; // EN: Retain the same object by another key. / RU: Удержать тот же объект по другому ключу.
            var bytes:ByteArray = new ByteArray(); // EN: Writable buffer owned by VM. / RU: Буфер записи принадлежит VM.
            bytes.writeObject(source); // EN: Encode one AMF3 graph. / RU: Записать один граф AMF3.
            bytes.position = 0; // EN: Rewind for decoding. / RU: Перемотать для чтения.
            var decoded:Dictionary = bytes.readObject() as Dictionary; // EN: Read a new graph. / RU: Прочитать новый граф.
            if (decoded != null) // EN: Validate the decoded type. / RU: Проверить декодированный тип.
            { // EN: Begin success branch. / RU: Начало ветки успеха.
                trace("graph", decoded["first"] === decoded["alias"], decoded["first"] !== numbers); // EN: Shared copy. / RU: Общая копия.
                var restored:Vector.<Number> = decoded["first"] as Vector.<Number>; // EN: Recover the concrete specialization. / RU: Восстановить специализацию.
                if (restored != null) // EN: Confirm concrete type. / RU: Проверить конкретный тип.
                { // EN: Begin typed branch. / RU: Начало ветки типа.
                    restored[1] = 7.5; // EN: Change the decoded vector. / RU: Изменить восстановленный вектор.
                    trace("alias", decoded["alias"][1], numbers[1]); // EN: Shared decoded alias; source unchanged. / RU: Общая ссылка; источник неизменен.
                } // EN: Finish typed branch. / RU: Конец ветки типа.
            } // EN: Finish successful decode. / RU: Конец успешного чтения.
            else // EN: Print a useful failure. / RU: Сообщить об ошибке.
            { // EN: Begin error branch. / RU: Начало ветки ошибки.
                trace("unexpected type"); // EN: Explicit diagnostic. / RU: Явная диагностика.
            } // EN: End error branch. / RU: Конец ветки ошибки.
        } // EN: All locals are managed; no native free required. / RU: Все локальные значения управляемы.
    } // EN: End document class. / RU: Конец класса документа.
} // EN: End package. / RU: Конец пакета.
