# styxput

[English](STYXPUT.md) · [API](API.ru.md)

В пакетной оболочке Inferno `sh` используйте `styxput [-r | -f] MOUNT FILE NAME`
после монтирования соединения DisVM. `MOUNT` — абсолютная точка маунта,
`FILE` — исходный путь VFS. С ключом `-f` аргумент `NAME` задаёт новое
имя в [каталоге RAM](RAM-FILES.ru.md) получателя, а команда возвращается
после загрузки. Без ключа `NAME` указывает зарезервированный слот `.dis`,
команда возвращается после загрузки. С `-r` она запускает этот слот и
ждёт результата VFS. Отказ и неподтверждённая запись дают ошибку оболочки.

```sh
styxput -r /peer ./job.dis job.dis
styxput -f /peer ./sample.dis sample.dis
```

[Реализация](../../libraries/styxput.b) · [Подготовка сессии](README.ru.md)
