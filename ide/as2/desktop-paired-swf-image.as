// Copyright (c) 2026 bhgv
// EN: Check the embedded image before handing its media to SWL.
// RU: Проверить встроенный растр перед передачей в SWL.


// EN: Check the declared dimensions with the existing decoder. Return the plan
// record with the original base64, or false if the staged image is invalid.
// RU: Проверить размеры действующим декодером. Вернуть запись с исходным
// base64 или false при неверном изображении.
desktopSWFImage = function(id, image, decoder) {
    var checked = decoder.decodeImage(image[3]);
    var valid = !!checked * !(checked.width - image[1]) * !(checked.height - image[2]);
    if (checked) {
        var disposed = checked.dispose();
    }
    var record = false;
    if (valid) {
        record = "J " + id + " " + image[3];
    }
    return record;
};
