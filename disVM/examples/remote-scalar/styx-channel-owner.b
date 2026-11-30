# Copyright (c) 2026 bhgv
# EN: Exercise direct Limbo sends and receives on the remote owner's arguments.
# RU: Проверить обычные отправку и приём Limbo на аргументах удалённого владельца.
implement Chainchannel;
include "chain-channel.m";

saved: array of ref Item;  # EN/RU: Retained input refs / удерживаемые входные ссылки.


# EN: Keep the caller's objects after this invocation has returned.
# RU: Сохранить объекты вызывающего после завершения этого вызова.
saveitems(input: chan of array of ref Item): int
{
    saved = <-input;
    return len saved;
}


# EN: Change the saved originals in a different call, then release their pins.
# RU: Изменить сохранённые оригиналы в другом вызове и снять удержания.
updateitems(delta: int): int
{
    count := len saved;
    for (i := 0; i < count; i++) {
        saved[i].number += delta;
    }
    saved = nil;
    return count;
}


# EN: Run a child using inherited channel authority, then return its outcome.
# RU: Запустить дочерний поток с унаследованным доступом к каналам и вернуть итог.
typed(input, output: chan of Payload, wide: chan of big): int
{
    result := chan of int;
    spawn typed_worker(input, output, wide, result);
    return <-result;
}


# EN: Select a typed payload, verify identity inside it, and send the altered value.
# RU: Выбрать типизированное значение, проверить общую ссылку и отправить изменения.
typed_worker(input, output: chan of Payload, wide: chan of big, result: chan of int)
{
    passed := 0;
    {
        wires := array[3] of chan of Payload;
        wires[1] = input;
        selected: (int, Payload);
        alt {
            selected = <-wires =>
                (member, (text, values, first, second)) := selected;
                if (member != 1 || text != "Юнибас" || len values != 900 || values[899] != 1798 ||
                    first == nil || first != second || first.number != 37) {
                    raise "wrong typed channel payload";
                }
                values[899] = -18;
                wide <-= big 1;
                if (<-wide != big 2 || second.number != 43) {
                    raise "the receiver did not observe the owner update";
                }
                first.number += 48;
                if (second.number != 91) {
                    raise "the alias did not observe the receiver update";
                }
                output <-= ("✓", values, first, second);
            other := <-wide =>
                raise "unexpected wide guard";
        }
        if (<-wide != big 9223372036854775807) {
            raise "wrong channel scalar";
        }
        passed = 1;
    } exception {
        * => passed = 0;
    }
    result <-= passed;
}


# EN: Report the change made at the remote reference, then update the original again.
# RU: Подтвердить изменение по удалённой ссылке и снова изменить исходный объект.
check_lease(item: ref Liveitem, data: chan of ref Liveitem, report: chan of int)
{
    if (<-report != 1 || item.number != 71 || item.wide != big 9007199254740994 ||
        item.fraction != 2.5 || item.small != byte 239 || item.text != "Юнибас ✓" ||
        item.child == nil || item.child.number != 53 || len item.values != 2 ||
        item.values[1] != 17 || len item.queue != 1 || hd item.queue != 19) {
        report <-= 0;
        return;
    }
    other := <-data;
    other.number += 9;
    data <-= other;
    item.child.number += 2;
    item.number = 81;
    item.text = nil;
    report <-= 1;
}


# EN: Return a buffered object and a separate acknowledgement channel.
# RU: Вернуть буферизованный объект и отдельный канал подтверждения.
livechannel(ignored: int): (chan of ref Liveitem, chan of int)
{
    object := ref Liveitem(61 + ignored, big 9007199254740993, 1.25, byte 238, "owner",
        array[] of {3, 5, 7}, ref Item(41), 23 :: 29 :: nil);
    data := chan[1] of ref Liveitem;
    report := chan of int;
    data <-= object;
    spawn check_lease(object, data, report);
    return (data, report);
}


# EN: Inspect the original byte array after the guest used it as a file buffer.
# RU: Проверить исходный массив байтов после файлового ввода-вывода гостя.
check_bytes(box: ref Bytebox, report: chan of int)
{
    ready := <-report;
    bytes := box.bytes;
    report <-= ready && bytes[0] == byte 'x' && bytes[1] == byte 129 &&
        bytes[2] == byte 0 && bytes[3] == byte 255 && bytes[4] == byte 'z';
}

livebytes(ignored: int): (chan of ref Bytebox, chan of int)
{
    box := ref Bytebox(array of byte "x...z");
    data := chan[1] of ref Bytebox;
    report := chan of int;
    data <-= box;
    spawn check_bytes(box, report);
    return (data, report);
}


# EN: Send a new provider object twice through a channel owned by the caller.
# RU: Дважды отправить новый объект провайдера по каналу клиента.
shareref(input, output: chan of ref Item): int
{
    item := ref Item(11);
    output <-= item;
    output <-= item;
    incoming := <-input;
    if (incoming != item || item.number != 47) {
        return 0;
    }
    item.number = 49;
    return 1;
}


# EN: Receive a byte, real and nil string, then send a new string.
# RU: Принять byte, real и строку nil, затем отправить новую строку.
scalars(tiny: chan of byte, fraction: chan of real, text: chan of string): int
{
    if (<-tiny != byte 251 || <-fraction != 1.25 || <-text != nil) {
        return 0;
    }
    text <-= "✓";
    return 1;
}


# EN: Return the existing input, nil, or a new buffered provider channel according to mode.
# RU: Вернуть исходный вход, nil или новый буферизованный канал провайдера согласно mode.
channelresult(input: chan of int, mode: int): chan of int
{
    case mode {
        0 => return input;
        1 => return nil;
        * => return chan[1] of int;
    }
}


# EN: Run the message exchange in a provider child and return the received channel.
# RU: Выполнить обмен сообщениями в дочернем потоке и вернуть принятый канал.
nested(input, output: chan of Relayed, known: chan of int): chan of int
{
    done := chan of chan of int;
    spawn relay_channels(input, output, known, done);
    return <-done;
}


# EN: Select from the caller's array and return it with the original slot and value.
# RU: Выбрать из массива клиента и вернуть его вместе с исходным индексом и значением.
choose(ports: array of chan of int): (int, int, array of chan of int)
{
    picked: (int, int);
    alt {
        picked = <-ports =>
            (slot, value) := picked;
            return (slot, value, ports);
    }
}


# EN: Check repeated and previously granted handles, then send them back.
# RU: Проверить повторный и ранее выданный каналы, затем отправить их обратно.
relay_channels(input, output: chan of Relayed, known: chan of int, done: chan of chan of int)
{
    {
        (first, ports, previously) := <-input;
        (second, repeated, again) := <-input;
        left := ports[0];
        if (first != "new" || second != "alias" || previously != known || len ports != 3 ||
            ports[1] != nil || ports[2] != known || left == nil || left != repeated[0] ||
            left != repeated[1] || left != again || left == known) {
            raise "channel identities changed inside a message";
        }
        left <-= 44;
        output <-= ("back", ports, left);
        done <-= left;
    } exception {
        * => done <-= nil;
    }
}


# EN: Verify alias identity and use input and the tuple of output/alias according to op.
# Return the computed int after completion, or raise on unexpected arguments.
# RU: Проверить совпадение ссылок и использовать input и кортеж output/alias по op.
# Возвращает int после завершения либо бросает ошибку неверных аргументов.
exchange(op: int, input: chan of int, ports: (chan of int, chan of int)): int
{
    (output, alias) := ports;
    if (alias != input) {
        raise "channel aliases lost";
    }
    case op {
        0 =>
            value := <-input;
            output <-= value + 17;
            return value - 17;
        1 =>
            output <-= -17;
            return 23;
        2 =>
            result := chan[1] of int;
            spawn pending(input, output, result);
            return <-result;
        3 =>
            return input == nil && output == nil;
        4 =>
            alt {
                value := <-input =>
                    return value + 1;
                value := <-output =>
                    return value - 1;
            }
        5 =>
            alt {
                output <-= -29 =>
                    return 31;
                * =>
                    return 37;
            }
        6 or 7 =>
            local := chan[1] of int;
            if (op == 6) {
                local <-= 77;
            }
            alt {
                value := <-local =>
                    return value;
                value := <-input =>
                    return value + 1;
                * =>
                    return -5;
            }
        8 or 9 or 10 or 11 =>
            return array_exchange(op, input, output);
    }
    raise "invalid channel example operation";
}


# EN: Select from a sparse proxy array and return its original index and value.
# op 8 blocks with two remote members. Modes 9–11 use a local member and a default.
# RU: Выбрать из разреженного массива прокси и вернуть исходный индекс и значение.
# Режим 8 ждёт два удалённых элемента. Режимы 9–11 добавляют локальный канал и default.
array_exchange(op: int, input, output: chan of int): int
{
    wires := array[4] of chan of int;
    wires[1] = input;
    picked := (19, 23);
    if (op == 8) {
        wires[3] = output;
        alt {
            value := <-input => return -1;
            picked = <-wires => {}
        }
    } else {
        local := chan[1] of int;
        if (op == 9) {
            local <-= 41;
        }
        wires[3] = local;
        alt {
            picked = <-wires => {}
            * => {
                (index, value) := picked;
                return -(index*100 + value);
            }
        }
    }
    (index, value) := picked;
    return index*100 + value;
}


# EN: Signal entry, then wait on an inherited proxy until the caller cancels.
# RU: Сообщить о входе, затем ждать на унаследованном прокси до отмены.
pending(input, output, result: chan of int)
{
    value := -91;
    {
        output <-= -23;
        value = <-input;
    } exception {
        * => {}
    }
    result <-= value;
}
