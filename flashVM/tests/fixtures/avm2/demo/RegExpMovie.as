// Copyright (c) 2026 bhgv
// EN: Exercise counted AS3 RegExp input and the four String regex methods.
// RU: Проверить вход RegExp с известной длиной и четыре строковых метода AS3.
package demo
{
    import flash.display.MovieClip;

    public class RegExpMovie extends MovieClip
    {
        // EN: Check matches, cursors, captures and replacements through Flex bytecode.
        // RU: Проверить совпадения, курсоры, захваты и замены через байткод Flex.
        public function RegExpMovie()
        {
            var subject:String = String.fromCharCode(55357, 56898, 0) + "Ab12 cD";
            var regex:RegExp = /(?P<head>[A-Z]+)(\d+)?/gi;
            var first:Array = regex.exec(subject);
            trace("capture", first[0], first[1], first[2], first["head"], first.index, regex.lastIndex,
                first.input === subject, regex is RegExp, "lastIndex" in regex);
            var second:Array = regex.exec(subject);
            trace("cursor", second[0], second[2], second.index, regex.lastIndex,
                regex.test(subject), regex.lastIndex);

            var late:* = regex;
            late["lastIndex"] = 6.9;
            var tester:Function = late["test"];
            trace("method", tester.length, tester.call(null, subject), regex.lastIndex,
                regex.global, regex.ignoreCase, regex.multiline, regex.source.length);
            var copy:RegExp = new RegExp(regex);
            trace("clone", copy !== regex, copy.lastIndex, RegExp(regex) === regex,
                copy.toString() === String(regex));
            regex.lastIndex = 99;
            var combined:Array = subject.match(regex);
            trace("global", combined.join("|"), regex.lastIndex, subject.match(/zz/g).length);
            regex.lastIndex = 7;
            trace("search", subject.search(regex), regex.lastIndex, subject.search("\\d+"),
                subject.search(undefined), subject.match(undefined) === null);

            trace("units", subject.search(/\u0000/), /я/i.test("Я"), /^b$/m.test("a\nb\nc"),
                /a.b/s.test("a\nb"), /a b/x.test("ab"), /^./.exec(subject)[0].length,
                (String.fromCharCode(55296) + "ab").search(/ab/));
            var flags:RegExp = /a b/sx;
            trace("flags", flags.dotall, flags.extended, regex.dotall, regex.extended);
            trace("split", "a,b-c".split(/([,-])/).join("|"), "a,b-c".split(/([,-])/, 3).join("|"),
                "ab".split(new RegExp("")).join("|"));
            trace("replace", "ab12 cd3".replace(/([a-z]+)(\d+)/g, "$2:$1:$&:$$"),
                "a.b".replace(".", "X"), "ba".replace(/a/, "[$`][$'][$&]"));
            // EN: Return callback offsets in UTF-16, and keep zero-width replacements finite.
            // RU: Вернуть позиции UTF-16 из обработчика и проверить конечность пустых замен.
            trace("callback", subject.replace(/\d+/g, function(found:String, offset:int, input:String):String
            {
                return "[" + offset + ":" + found + ":" + input.length + "]";
            }).slice(3), "a".replace(/^|$/g, "-"));
            try
            {
                new RegExp("(");
            }
            catch (err:SyntaxError)
            {
                trace("syntax", err is SyntaxError);
            }
        }
    }
}
