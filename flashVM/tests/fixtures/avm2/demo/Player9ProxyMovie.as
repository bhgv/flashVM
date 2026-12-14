// Copyright (c) 2026 bhgv
// EN: Exercise Proxy dispatch, QName operands and ordinary fixed traits.
// RU: Проверить диспетчеризацию Proxy, операнды QName и обычные трейты.
package demo
{
    import flash.display.MovieClip;
    import flash.utils.Proxy;

    public class Player9ProxyMovie extends MovieClip
    {
        // EN: Run both static and runtime-name operations on the same Proxy.
        // RU: Проверить статические и динамические имена на одном Proxy.
        public function Player9ProxyMovie()
        {
            var value:ProxyRecord = new ProxyRecord();
            var publicView:Object = value;
            var key:String = "late";
            publicView.answer = 40;
            publicView[key] = 2;
            var qualified:QName = new QName("urn:flashvm:labels", "name");
            publicView[qualified] = "qualified";
            value.fixed = "fixed";
            trace("proxy-get|" + publicView.answer + "|" + publicView[key] + "|" +
                publicView[qualified] + "|" + publicView["fixed"] + "|" + (publicView is Proxy));
            var methodName:String = "invoke";
            trace("proxy-call|" + publicView.sum(1, 2) + "|" + publicView[methodName](3) + "|" + value.direct());
            trace("proxy-has|" + ("answer" in value) + "|" + ("unknown" in value) + "|" + ("fixed" in value));
            trace("proxy-delete|" + delete publicView.answer + "|" + delete publicView[key] + "|" +
                ("answer" in value) + "|" + ("late" in value));
            var names:String = "";
            for (var item:String in value)
            {
                names += item;
            }
            var values:String = "";
            for each (var cell:String in value)
            {
                values += cell;
            }
            trace("proxy-enum|" + names + "|" + values);
            verifyBase();
        }

        // EN: Check the native error for a missing override.
        // RU: Проверить нативную ошибку при отсутствии переопределения.
        private function verifyBase():void
        {
            try
            {
                var base:Object = new Proxy();
                trace(base.missing);
            }
            catch (err:Error)
            {
                trace("proxy-base|" + err.errorID);
            }
        }
    }
}
