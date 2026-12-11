// Copyright (c) 2026 bhgv
// EN: Exercise runtime property keys and typed errors in a Flash Player 9 movie.
// RU: Проверить динамические ключи и типизированные ошибки в фильме Flash Player 9.
package demo
{
    import flash.display.MovieClip;
    import flash.errors.EOFError;
    import flash.errors.IOError;

    public dynamic class DynamicMovie extends MovieClip
    {
        public function DynamicMovie()
        {
            var a:* = new DynamicBag();
            var b:* = new DynamicBag();
            var key:String = "fixed";
            a[key] = 9;
            a.payload = "text";
            a[5] = 17;
            var counted:String = "a\u0000b";
            a[counted] = "counted";
            trace("own", a.fixed, b.fixed, a.payload, b.payload, a[5], a[counted]);
            trace("contains", "fixed" in a, counted in a, "payload" in b);
            a.callback = a.addThree;
            key = "callback";
            trace("call", a[key](4));
            a[key](5);
            key = "fixed";
            trace("delete", delete a.payload, delete a[counted], delete a[key], a.fixed, counted in a);
            a.writeOnly = 13;
            trace("accessor", a.fixed, "readOnly" in a, delete a.readOnly);
            try
            {
                a.readOnly = 88;
                trace("unexpected write");
            }
            catch (readonly:ReferenceError)
            {
                trace("readonly", readonly.errorID);
            }
            var sealed:* = new SealedBag();
            try
            {
                sealed.unknown = 1;
                trace("unexpected sealed write");
            }
            catch (write:ReferenceError)
            {
                trace("sealed write", write.errorID);
            }
            key = "unknown";
            try
            {
                trace(sealed[key]);
            }
            catch (read:ReferenceError)
            {
                trace("sealed read", read.errorID, key in sealed, delete sealed[key]);
            }
            var error:* = new EOFError("short", 2030);
            error.name = "renamed";
            var kind:* = IOError;
            trace("types", error is EOFError, error is IOError, error is Error, error is TypeError,
                error is kind, (error as IOError) === error, error.errorID);
            try
            {
                throw error;
            }
            catch (other:TypeError)
            {
                trace("unexpected catch");
            }
            catch (io:IOError)
            {
                trace("caught", io.toString());
            }
            var clip:* = this;
            key = "x";
            clip[key] = 3;
            clip.extra = 8;
            trace("clip", clip[key], clip.extra, key in clip, delete clip[key]);
            var literal:Object = {n: 6};
            trace("plain", "n" in literal, delete literal.n, "n" in literal);
        }
    }
}

dynamic class DynamicBag
{
    public var fixed:int = 2;
    public function addThree(x:int):int { return x + 3; }
    public function set writeOnly(value:int):void { fixed = value; }
    public function get readOnly():int { return fixed; }
}

class SealedBag
{
}
