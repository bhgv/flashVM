// Copyright (c) 2026 bhgv
// EN: Exercise optional Player 9 services with and without a native provider.
// RU: Проверить необязательные службы Player 9 с нативным провайдером и без него.
package demo
{
    import adobe.utils.CustomActions;
    import adobe.utils.MMEndCommand;
    import adobe.utils.MMExecute;
    import adobe.utils.ProductManager;
    import adobe.utils.XMLUI;
    import flash.display.Sprite;
    import flash.events.EventDispatcher;
    import flash.geom.Rectangle;
    import flash.printing.PrintJob;
    import flash.printing.PrintJobOptions;
    import flash.profiler.heapDump;
    import flash.text.CSMSettings;
    import flash.text.TextRenderer;

    public class Player9OptionalMovie extends Sprite
    {
        // EN: Exercise standalone state and the conditional printing and authoring paths.
        // RU: Проверить автономное состояние и условные ветви печати и авторской среды.
        public function Player9OptionalMovie()
        {
            trace("text-default|" + TextRenderer.displayMode + "|" + TextRenderer.maxLevel);
            TextRenderer.displayMode = "lcd";
            TextRenderer.antiAliasType = "advanced";
            TextRenderer.maxLevel = 7;
            try
            {
                TextRenderer.maxLevel = 42;
            }
            catch (bad:ArgumentError)
            {
                trace("text-invalid|" + bad.errorID);
            }
            trace("text-state|" + TextRenderer.displayMode + "|" + TextRenderer.maxLevel + "|" + TextRenderer.antiAliasType);
            var product:ProductManager = new ProductManager("airappinstaller");
            trace("product|" + (product is EventDispatcher) + "|" + product.installed + "|" +
                product.running + "|" + product.installedVersion + "|" + product.launch("") + "|" + product.download("", "", []));
            heapDump("checkpoint");
            var job:PrintJob = new PrintJob();
            trace("paper-before|" + (job is EventDispatcher) + "|" + job.paperWidth + "|" + job.orientation);
            var accepted:Boolean = job.start();
            trace("print|" + accepted);
            if (accepted)
            {
                trace("paper|" + job.paperHeight + "|" + job.paperWidth + "|" +
                    job.pageHeight + "|" + job.pageWidth + "|" + job.orientation);
                job.addPage(this, new Rectangle(2, 4, 17, 19), new PrintJobOptions(true), 1);
                job.addPage(this);
                job.send();
            }
            try
            {
                job.addPage(this);
            }
            catch (inactive:Error)
            {
                trace("no-active-print|" + inactive.errorID);
            }
            var answer:String = MMExecute("fixture");
            trace("authoring|" + answer + "|" + CustomActions.actionsList.length);
            if (answer != "")
            {
                CustomActions.installActions("demo", "<action/>");
                trace("registered|" + CustomActions.getActions("demo"));
                CustomActions.uninstallActions("demo");
                XMLUI.setProperty("key", "value");
                trace("dialog|" + XMLUI.getProperty("key"));
                XMLUI.accept();
                XMLUI.cancel();
                MMEndCommand(true, "done");
                TextRenderer.setAdvancedAntiAliasingTable("Test", "regular", "dark", [new CSMSettings(12, 0, 0)]);
            }
        }
    }
}
