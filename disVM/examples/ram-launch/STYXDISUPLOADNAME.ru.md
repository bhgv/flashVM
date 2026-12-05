# styxdisuploadname

[English](STYXDISUPLOADNAME.md) · [API](API.ru.md)

Объявление `int styxdisuploadname(const char *name)` находится в `dis_upload.h`. Линкуйте `styx_client` из DisVM. Передайте заимствованную строку с завершающим нулём или `NULL`. Результат `1` означает имя длиной до 31 байта ASCII, начинающееся буквой или цифрой и заканчивающееся на `.dis`. Разрешены буквы, цифры, точка, подчёркивание и дефис. При остальных значениях результат `0`. Проверка имени не обращается к VFS. Например, `styxdisuploadname("job.dis")` возвращает `1`.

[Реализация](../../native/client/dis_upload.c) · [Загрузка](STYXDISUPLOAD.ru.md)
