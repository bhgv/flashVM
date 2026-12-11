/* Copyright (c) 2026 bhgv
 * EN: Return a closure with an activation retained by a package-level function.
 * RU: Вернуть замыкание с активацией, удерживаемой функцией уровня пакета.
 */
package demo {
    // EN: Capture offset in the returned function and call through its own callee.
    // RU: Захватить offset и вызвать возвращённую функцию через её callee.
    public function argumentFactory(offset:int):Function {
        return function(level:int):int {
            // EN: Retain the lexical offset and pass the explicitly supplied receiver.
            // RU: Сохранить лексическое смещение и передать явно заданного получателя.
            if (level == 0) {
                return offset + this.bias;
            }
            var active:Function = arguments.callee;
            return active.call(this, level - 1) + 1;
        };
    }
}
