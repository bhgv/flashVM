// Copyright (c) 2026 bhgv
// EN: Probe inherited prototype identities and how their methods receive arguments.
// RU: Проверить идентичность унаследованных прототипов и аргументы их методов.
package demo
{
    import flash.display.MovieClip;

    public class PrototypeMembershipMovie extends MovieClip
    {
        // EN: Inspect native, authored and primitive cases through dynamic and detached calls.
        // RU: Проверить встроенные и авторские типы и примитивы при динамическом и отделённом вызове.
        public function PrototypeMembershipMovie()
        {
            var plain:* = {};
            var list:* = [3];
            var top:* = Object.prototype;
            var array:* = Array.prototype;
            var authored:* = new ProtoDerived();
            var derived:* = ProtoDerived.prototype;
            var base:* = ProtoBase.prototype;
            var method:Function = top.isPrototypeOf;
            trace("root", top.isPrototypeOf(plain), top.isPrototypeOf(list), top.isPrototypeOf(authored),
                top.isPrototypeOf(4), top.isPrototypeOf("x"), top.isPrototypeOf(true), top.isPrototypeOf(null),
                top.isPrototypeOf(undefined), top.isPrototypeOf(top), top.isPrototypeOf());
            try
            {
                top.isPrototypeOf(plain, 1);
            }
            catch (error:ArgumentError)
            {
                trace("arity", error.errorID);
            }
            trace("native", array.isPrototypeOf(list), array.isPrototypeOf(array), array.isPrototypeOf(derived),
                top.isPrototypeOf(array), top.isPrototypeOf(derived), array.isPrototypeOf(plain));
            trace("authored", base.isPrototypeOf(authored), derived.isPrototypeOf(authored),
                base.isPrototypeOf(derived), derived.isPrototypeOf(base), authored.isPrototypeOf(authored));
            trace("calls", list.isPrototypeOf(plain), plain.isPrototypeOf(list), method.call(array, list),
                method.call(top, plain), method.length);
            checkLateTypeErrors(authored);
        }


        // EN: Check both late type opcodes with nonclass objects and primitive operands.
        // RU: Проверить обе инструкции с вычисленным типом для неклассовых объектов и примитивов.
        private function checkLateTypeErrors(value:*):void
        {
            for each (var target:* in [{}, undefined, null, 2])
            {
                try
                {
                    trace(value is target);
                }
                catch (isError:TypeError)
                {
                    trace("is", isError.errorID);
                }
                try
                {
                    trace(value as target);
                }
                catch (asError:TypeError)
                {
                    trace("as", asError.errorID);
                }
            }
        }
    }
}


// EN: Supply the lower prototype in the chain. RU: Объявить базовый прототип цепочки.
dynamic class ProtoBase
{
}


// EN: Supply a distinct authored prototype. RU: Объявить отдельный авторский прототип.
dynamic class ProtoDerived extends ProtoBase
{
}
