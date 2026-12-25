# Кооперативная остановка потоков и ожидание нескольких потоков

В переносимый C89 API добавлены [`fvm_worker_stop`](../include/flashvm/worker.h#L99), [`fvm_worker_stop_requested`](../include/flashvm/worker.h#L103) и [`fvm_worker_join_all`](../include/flashvm/worker.h#L111).

`stop` **не завершает поток принудительно**: он устанавливает защищённый синхронизацией флаг отмены и пробуждает поток с отложенным запуском. Функция потока должна сама проверять флаг через `stop_requested` и корректно возвращаться. Произвольный блокирующий ввод-вывод и прямые вызовы C API каналов не
прерываются автоматически. Скриптовая обёртка локального канала (в том
числе вызов через [`fvm_object_call`](../include/flashvm/value.h#L184)) допускает кооперативную отмену
ожидания send/recv: возвращает исключение с кодом [`FVM_RESOURCE_CANCELLED`](../include/flashvm/exception.h#L27),
не закрывая канал и не забирая недоставленное сообщение. Перед уничтожением дескриптора обязательно выполнить `join`. `join_all` ожидает все потоки, даже если один завершился с ошибкой; возвращает первую ошибку, отклоняет повторяющиеся и нулевые дескрипторы. Строковые результаты принадлежат дескрипторам потоков до их уничтожения.

Функция потока получает отдельный контекст интерпретатора. Для безопасной передачи дескриптора в userdata следует создать поток в приостановленном состоянии, записать дескриптор в userdata и лишь затем запустить поток или запросить остановку. Указатель userdata не копируется. Объекты VM между контекстами не разделяются.

Рабочий пример C89: `examples/embedding/worker_stop/main.c`.

С v0.2498 [платформенный флаг отмены](../ports/stop_flag.h) использует
атомарные операции GCC/Clang acquire/release либо interlocked MSVC.
[Ожидание worker](../src/capi/worker_c.c) читает флаг при удержании
мьютекса канала без повторного захвата мьютекса worker; иначе отмена и
пробуждение приобрели бы замки в противоположном порядке. Флаг обнулён
до публикации, меняется только с нуля на единицу и освобождается после join.
[Тест отмены каналов](../tests/worker_stop_channel.c) проверяет
заполненную и пустую локальную очередь, ожидающий и приостановленный
поток, повторный stop, код исключения и сохранение ожидающих сообщений.
Компиляция и выполнение ветки MSVC ещё требуют проверки в Windows.

**Ограничения:** объект `thread` в ActionScript пока отсутствует. Нет принудительного прерывания произвольного нативного кода и итератора завершения нескольких потоков. В этой среде проверяется сборка Linux; другие платформы требуют отдельной проверки.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
| `FVM_RESOURCE_CANCELLED` | macro / define | [include/flashvm/exception.h:27](../include/flashvm/exception.h#L27) |
| `fvm_worker_join_all` | function | [include/flashvm/worker.h:111](../include/flashvm/worker.h#L111) |
| `fvm_worker_stop` | function | [include/flashvm/worker.h:99](../include/flashvm/worker.h#L99) |
| `fvm_worker_stop_requested` | function | [include/flashvm/worker.h:103](../include/flashvm/worker.h#L103) |
<!-- source-links:end -->
