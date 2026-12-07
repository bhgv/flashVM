// Copyright (c) 2026 bhgv
// EN: Hand a worker a private channel token and collect its completed handle.
// RU: Передать потоку жетон частного канала и собрать завершённый дескриптор.
// See ACTIONSCRIPT_EXTENSIONS.md. Run this movie in a player with Styx channels.
// См. ACTIONSCRIPT_EXTENSIONS.ru.md. Запустите фильм в плеере с каналами Styx.


// EN: Open an independent fid in the worker and return the input after sending it.
// RU: Открыть собственный fid потока и вернуть вход после отправки.
function echo(input) {
    var port = new Channel(input[0]); // Open the granted queue. Открыть переданную очередь.
    port.send(input[1]);              // Send before retiring this fid. Отправить до снятия fid.
    port.close();                    // The owner's fid still holds the message. Сообщение держит fid владельца.
    return input[1];                 // Return the same value independently. Вернуть значение отдельно.
} // Leave the worker function. Завершить функцию потока.

var pipe = new Channel(1);                    // One whole message fits. Помещается одно сообщение.
var worker = thread.runSuspended("echo", [pipe.token, 42]); // Pass a token and value. Передать жетон и значение.
worker.start();                               // Permit the worker to open its fid. Разрешить потоку открыть fid.
var message = pipe.recv();                    // Receive 42. Принять 42.
var result = worker.join();                   // Join and read the separate result 42. Дождаться отдельного результата 42.
worker = null;                                // Drop the script reference. Снять ссылку скрипта.
var collected = gc.collect();                 // Reclaim the handle. Собрать дескриптор.
pipe.close();                                 // Release the last enrollment. Снять последнее участие.
