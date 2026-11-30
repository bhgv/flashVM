// Copyright (c) 2026 bhgv
// EN: Expose the exact retirement boundary of the last byte mailbox in the fixture.
// RU: Проверить точную границу отзыва последней байтовой очереди сценария.


// EN: Return one while the native resource is still published.
// RU: Вернуть единицу, пока нативный ресурс ещё действует.
function active(ignored) {
    var flag = 0;
    if (carrierPort.active()) {
        flag = 1;
    }
    return flag;
}
