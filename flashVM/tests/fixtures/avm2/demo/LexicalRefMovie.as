// Copyright (c) 2026 bhgv
// EN: Find typed slots in ordinary Flex activations and retain them across method returns.
// RU: Найти типизированные слоты в активациях Flex и сохранить их после выхода из методов.
package demo
{
    import flash.display.MovieClip;
    import flashvm.Ref;


    public class LexicalRefMovie extends MovieClip
    {
        // EN: Exercise lexical shadowing, closure lifetime and missing or read-only slots.
        // RU: Проверить затенение, время жизни замыкания и отсутствующие или неизменяемые слоты.
        public function LexicalRefMovie()
        {
            var pair:Object = this.makeSlots();
            var outer:Ref = pair.bind();
            outer.value = 19.75;
            trace("retained", pair.read(), pair.manual.value);

            var inner:Object = pair.shadow(50);
            trace("nearest", inner.cell.value, inner.read(), pair.read());
            inner.cell.value = 22;
            trace("independent", inner.read(), pair.read());

            try
            {
                Ref.lexical("missing");
            }
            catch (err:ReferenceError)
            {
                trace("missing", err.errorID);
            }
            try
            {
                this.readOnly(5)();
            }
            catch (err:ReferenceError)
            {
                trace("read only", err.errorID);
            }
        }


        // EN: Retain a counted name in the outer activation and shadow it in an inner one.
        // RU: Удержать счётчик внешней активации и затенить его во внутренней.
        private function makeSlots():Object
        {
            var count:int = 7;
            var manual:Ref = Ref.lexical("count");
            trace("seed", manual.value);
            return {
                manual: manual,
                read: function():int { return count; },
                bind: function():Ref {
                    var dynamicScope:Object = {count: 600};
                    if (count < 0)
                    {
                        return null;
                    }
                    with (dynamicScope)
                    {
                        return Ref.lexical("count");
                    }
                },
                shadow: function(count:int):Object {
                    var read:Function = function():int { return count; };
                    var cell:Ref = Ref.lexical("count");
                    cell.value = -3.75;
                    return {cell: cell, read: read};
                }
            };
        }


        // EN: Keep a runtime-initialized const in the defining method's activation.
        // RU: Сохранить вычисляемую константу в активации определяющего метода.
        private function readOnly(input:int):Function
        {
            const fixed:int = input;
            return function():Ref {
                if (fixed != 5)
                {
                    return null;
                }
                return Ref.lexical("fixed");
            };
        }
    }
}
