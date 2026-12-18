// Copyright (c) 2026 bhgv
// EN: Deliver a detached curve plan to the pane that owns it.
// RU: Доставить отделённый план кривых владеющей им панели.


// EN: Capture pane in this invocation's parameter binding until its task completes.
// RU: Сохранить pane в привязке параметра этого вызова до завершения его задачи.
function watchDesktopVectorResult(pane) {
    var subscribed = pane.task.onDone(function(reply) {
        pane.reply = reply;
        pane.task = false;
    });
}
