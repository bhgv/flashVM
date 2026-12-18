/* Copyright (c) 2026 bhgv
 * EN: Initial AS3 desktop view for the paired IDE session.
 * RU: Начальное представление AS3 для парного сеанса IDE.
 */
package {
    import flash.display.Sprite;

    // EN: Draw the migration preview without relying on the AS2 widgets.
    // RU: Отобразить экран переноса без виджетов AS2.
    public class DesktopView extends Sprite {


        // EN: Draw the desktop background and migration status when the movie starts.
        // RU: Отобразить фон и состояние переноса при запуске фильма.
        public function DesktopView() {
            trace("Dis IDE AS3 view ready");
            graphics.beginFill(0x192331);
            graphics.drawRect(0, 0, 960, 640);
            graphics.endFill();
            graphics.beginFill(0x26374a);
            graphics.drawRect(0, 0, 960, 48);
            graphics.endFill();
            graphics.beginFill(0x75b9ad);
            graphics.drawRect(24, 21, 64, 6);
            graphics.endFill();
        }
    }
}
