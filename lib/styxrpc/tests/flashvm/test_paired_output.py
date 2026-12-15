# Copyright (c) 2026 bhgv
# EN: Check paired launcher pipe backpressure and partial timeout diagnostics.
# RU: Проверить переполнение канала вывода и частичную трассу при тайм-ауте пары.
from pathlib import Path
import sys
import tempfile

from run import paired_exchange

READY = "provider reached exchange"  # Provider trace required by the successful test.
COMPLETE = "client saw reply"  # Requester success marker.
HELD = "client is waiting"  # Requester trace required in timeout diagnostics.

PROVIDER = """
import socket
import sys

kind, address = sys.argv[1:3]
if kind == "--fd":
    listener = None
    connection = socket.socket(fileno=int(address))
else:
    listener = socket.create_server((address, 0))
    print("styx listening", listener.getsockname()[1], flush=True)
    connection, _ = listener.accept()
with connection:
    print("x" * (1024 * 1024), flush=True)
    print(sys.argv[4], flush=True)
    connection.sendall(b"+")
    connection.recv(1)
if listener is not None:
    listener.close()
"""  # Write more than a pipe buffer before allowing the client to continue.

CLIENT = """
import socket
import sys
import time

kind, address = sys.argv[1:3]
connection = (socket.socket(fileno=int(address)) if kind == "--styx-mount-fd" else
              socket.create_connection((address, int(sys.argv[3]))))
with connection:
    if connection.recv(1) != b"+":
        raise RuntimeError("no ready reply from provider")
    print(sys.argv[5], flush=True)
    if sys.argv[4] == "hold":
        time.sleep(20)
"""  # Report receipt before deliberate delay so timeout must include this marker.


# EN: Launch each transport with a large provider trace, then verify both trace
# markers survive when a separate client run reaches its deadline.
# RU: Запустить оба транспорта с большим выводом провайдера и проверить
# сохранение маркеров при отдельном прогоне с тайм-аутом вызывающей стороны.
def main():
    with tempfile.TemporaryDirectory(prefix="styxrpc-paired-output-") as work:
        for tcp in (False, True):
            def command(program, connection, *tail):
                # EN: Give the socketpair and TCP helpers the same argv shape.
                # RU: Выравнять форму аргументов у socketpair и TCP.
                options = connection if len(connection) == 3 else [*connection, ""]
                return [sys.executable, "-c", program, *options, *tail]

            def provider(connection):
                # EN: Start the synthetic provider on the selected transport.
                # RU: Запустить проверочного провайдера на выбранном транспорте.
                return command(PROVIDER, connection, READY)

            def complete(connection):
                # EN: Read once and exit cleanly.
                # RU: Один раз прочитать и завершиться.
                return command(CLIENT, connection, "complete", COMPLETE)

            def hold(connection):
                # EN: Read once and withhold client exit until the deadline.
                # RU: Один раз прочитать и задержать завершение до тайм-аута.
                return command(CLIENT, connection, "hold", HELD)

            paired_exchange(Path(work), provider, complete, COMPLETE, (READY,), timeout=5, tcp=tcp)
            try:
                paired_exchange(Path(work), provider, hold, COMPLETE, (READY,), timeout=2, tcp=tcp)
            except RuntimeError as error:
                message = str(error)
                if "client timed out after 2 seconds" not in message or READY not in message or HELD not in message:
                    raise RuntimeError("paired timeout omitted its cause or a peer's output") from error
            else:
                raise RuntimeError("paired exchange accepted a stalled client")


if __name__ == "__main__":
    main()
