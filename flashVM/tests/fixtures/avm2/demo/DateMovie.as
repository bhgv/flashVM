// Copyright (c) 2026 bhgv
// EN: Exercise SWF 9 Date construction, calendar projection and AMF timestamps.
// RU: Проверить создание Date, календарные поля и время AMF в SWF 9.
package demo
{
    import flash.display.MovieClip;
    import flash.net.ObjectEncoding;
    import flash.utils.ByteArray;

    public class DateMovie extends MovieClip
    {
        // EN: Run independent calendar and encoding checks in trace order.
        // RU: Запустить независимые проверки календаря и кодирования в порядке вывода.
        public function DateMovie()
        {
            chronology();
            setters();
            clocks();
            properties();
            parsing();
            serialization();
        }

        // EN: Set calendar properties across carry boundaries, both locally and in UTC.
        // RU: Установить календарные свойства с переносом в местном времени и UTC.
        private function properties():void
        {
            var local:Date = new Date(2000, 0, 1, 0);
            local.fullYear = 2004;
            local.month = 1;
            local.date = 29;
            local.hours = 25;
            local.minutes = -2;
            local.seconds = 61;
            local.milliseconds = -1;
            trace("local properties", local.fullYear, local.month, local.date,
                local.day, local.hours, local.minutes, local.seconds, local.milliseconds);
            var utc:Date = new Date(Date.UTC(2000, 0, 1));
            utc.fullYearUTC = 1999;
            utc.dateUTC = 0;
            utc.minutesUTC = 60;
            utc.secondsUTC = -1;
            utc.millisecondsUTC = 1001;
            trace("UTC properties", utc.fullYearUTC, utc.monthUTC, utc.dateUTC,
                utc.hoursUTC, utc.minutesUTC, utc.secondsUTC, utc.millisecondsUTC);
        }

        // EN: Check UTC projections, local timezone consistency and method binding.
        // RU: Проверить UTC, согласованность местного пояса и привязку методов.
        private function chronology():void
        {
            var date:Date = new Date(Date.UTC(2000, 1, 29, 12, 34, 56, 789));
            var get:Function = date.getUTCDate;
            var utcKey:String = "UTC";
            var utc:Function = Object(Date)[utcKey];
            trace("leap", date is Date, Number(date), date.fullYearUTC, date.monthUTC, get(),
                date.getUTCHours(), date.getUTCMinutes(), date.getUTCSeconds(),
                date.getUTCMilliseconds(), date.dayUTC, utc(2000, 0, 1));
            trace("text", date.toUTCString(), typeof Date() == "string", typeof String(date) == "string");
            var local:Date = new Date(2000, 1, 29, 12, 34, 56, 789);
            var expected:Number = Date.UTC(2000, 1, 29, 12, 34, 56, 789);
            trace("local", local.fullYear, local.month, local.date, local.hours, local.minutes,
                local.time == expected + local.timezoneOffset * 60000,
                Number(new Date()) > expected);
            var pre:Date = new Date(-1.9);
            trace("negative", pre.valueOf(), pre.fullYearUTC, pre.monthUTC, pre.dateUTC,
                pre.hoursUTC, pre.minutesUTC, pre.secondsUTC, pre.millisecondsUTC);
            trace("normalized", Date.UTC(99, 12, 0, 24), Date.UTC(0, 0, 1));
            var winter:Date = new Date(2000, 0, 15, 12);
            var summer:Date = new Date(2000, 6, 15, 12);
            trace("zones", winter.timezoneOffset, summer.timezoneOffset);
        }

        // EN: Update calendar fields, including optional and invalid inputs.
        // RU: Обновить поля календаря, включая необязательные и недопустимые аргументы.
        private function setters():void
        {
            var date:Date = new Date(Date.UTC(2000, 0, 31, 5, 6, 7, 8));
            date.monthUTC = 1;
            var key:String = "hoursUTC";
            Object(date)[key] = 9;
            date.setUTCMinutes(30, 45, 50);
            trace("setters", date.fullYearUTC, date.monthUTC, date.dateUTC, date.hoursUTC,
                date.minutesUTC, date.secondsUTC, date.millisecondsUTC);
            date.setUTCMonth(13, 0);
            date.setUTCMilliseconds(1500);
            date.setUTCSeconds(-1);
            trace("rollover", date.fullYearUTC, date.monthUTC, date.dateUTC, date.minutesUTC,
                date.secondsUTC, date.millisecondsUTC);
            date.time = -1.9;
            trace("set-time", date.getTime(), date.millisecondsUTC);
            date.setTime(Number.NaN);
            var invalid:Number = date.getUTCMonth();
            date.setUTCMonth(3);
            var stillInvalid:Number = date.time;
            date.setUTCFullYear(2000, 1, 29);
            var repaired:Number = date.time;
            var readOnly:String = "dayUTC";
            try
            {
                Object(date)[readOnly] = 2;
            }
            catch (e:ReferenceError)
            {
                trace("readonly", e.errorID);
            }
            trace("recover", invalid != invalid, stillInvalid != stillInvalid, repaired);
            var huge:Date = new Date(8640000000000001);
            trace("invalid", huge.toString(), huge.toUTCString());
        }

        // EN: Exercise both clock modes at month, day, hour and second carry boundaries.
        // RU: Проверить оба режима часов при переносе месяца, дня, часа и секунды.
        private function clocks():void
        {
            var local:Date = new Date(2000, 0, 1, 1);
            local.setFullYear(2001, 12, 0);
            local.setDate(32);
            local.setMonth(-1);
            local.setHours(25, 2, 3, 4);
            local.setMinutes(63, 4, 5);
            local.setSeconds(62, 6);
            local.setMilliseconds(-1);
            trace("local carry", local.getFullYear(), local.getMonth(), local.getDate(),
                local.getDay(), local.getHours(), local.getMinutes(), local.getSeconds(),
                local.getMilliseconds(), local.getTimezoneOffset() === local.timezoneOffset);
            var utc:Date = new Date(Date.UTC(2000, 0, 1));
            utc.setUTCDate(0);
            utc.setUTCHours(24, 0, 0, 1);
            trace("UTC carry", utc.getUTCFullYear(), utc.getUTCMonth(), utc.getUTCDate(),
                utc.getUTCDay(), utc.getUTCMilliseconds(), Date.length);
            var lengthKey:String = "length";
            try
            {
                Object(Date)[lengthKey] = 4;
            }
            catch (constant:ReferenceError)
            {
                trace("Date length", constant.errorID, Date.length);
            }
        }

        // EN: Parse independent UTC, local numeric and Flash-formatted strings.
        // RU: Разобрать независимые строки UTC, местную числовую дату и текст Flash.
        private function parsing():void
        {
            var utc:Number = Date.UTC(2000, 1, 29, 12, 34, 56);
            var date:Date = new Date("Tue Feb 29 07:04:56 GMT-0530 2000");
            var exported:String = date.toString();
            var slash:Date = new Date("2/29/2000 12:34:56 PM GMT+0000");
            var midnight:Date = new Date("Thu Jan 1 1970 UTC");
            var bad:Number = Date.parse("31/99/2000 10:34");
            trace("parse", date.time == utc, Date.parse(exported) == utc, slash.time == utc,
                midnight.time, Date.parse(date.toUTCString()) == utc, bad != bad,
                Date.parse("Thu Jan 1 00:09:00 GMT+0009 1970"));
            var local:Date = new Date("Sat Nov 30 1974");
            trace("local-text", local.fullYear, local.month, local.date, local.hours,
                local.toDateString(), local.toLocaleDateString());
            var afternoon:Date = new Date(2000, 1, 29, 13, 4, 5);
            trace("time-text", afternoon.toTimeString().substr(0, 12),
                afternoon.toLocaleString(), afternoon.toLocaleTimeString());
        }

        // EN: Copy counted bytes to a comma-separated expected wire sequence.
        // RU: Скопировать байты в разделённую запятыми последовательность для сверки.
        private function wire(bytes:ByteArray):String
        {
            var list:Array = [];
            for (var i:uint = 0; i < bytes.length; ++i)
            {
                list.push(bytes[i]);
            }
            return list.join(",");
        }

        // EN: Check both AMF date markers and AMF3 identity references.
        // RU: Проверить оба маркера даты AMF и ссылки идентичности AMF3.
        private function serialization():void
        {
            var date:Date = new Date(0);
            var bytes:ByteArray = new ByteArray();
            bytes.writeObject([date, date]);
            trace("amf3-wire", wire(bytes));
            bytes.position = 0;
            var same:Array = bytes.readObject() as Array;
            trace("amf3-date", same[0] is Date, same[0] === same[1], same[0].getTime());
            bytes.length = 0;
            bytes.objectEncoding = ObjectEncoding.AMF0;
            bytes.writeObject(date);
            trace("amf0-wire", wire(bytes));
            bytes.position = 0;
            var decoded:Date = bytes.readObject() as Date;
            trace("amf0-date", decoded !== date, decoded.fullYearUTC, decoded.millisecondsUTC);
            bytes.length = 0;
            bytes.writeObject([date, date]);
            bytes.position = 0;
            var separate:Array = bytes.readObject() as Array;
            trace("amf0-date-copy", separate[0] !== separate[1], separate[0].time, separate[1].time);
            bytes.length = 0;
            bytes.objectEncoding = ObjectEncoding.AMF3;
            bytes.writeByte(8);
            bytes.writeByte(0);
            bytes.position = 0;
            try
            {
                bytes.readObject();
            }
            catch (invalidReference:ArgumentError)
            {
                trace("amf3-ref-error", invalidReference.errorID, bytes.position);
            }
        }
    }
}
