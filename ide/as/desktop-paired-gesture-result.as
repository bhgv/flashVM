// Copyright (c) 2026 bhgv
// EN: Publish each detached gesture result to its own transaction.
// RU: Опубликовать результат отделённого жеста в его транзакции.


// EN: Retain the owner's gesture in a per-call binding until completion.
// RU: Сохранить жест владельца в привязке вызова до завершения потока.
function watchDesktopGestureResult(gesture) {
    var subscribed = gesture.task.onDone(function(result) {
        gesture.reply = result;
        gesture.task = false;
    });
}
