# Copyright (c) 2026 bhgv
# EN: Keep the selected debugger endpoint and its stop state on one Limbo owner.
# RU: Хранить выбранный отладочный маршрут и состояние остановки в одном владельце Limbo.
implement Idedebug;
include "sys.m";
include "idedebug.m";
include "limboscript.m";
include "fircompiler.m";
include "idefileops.m";
include "processctl.m";

sys: Sys; # Immutable system module shared by session owners.


# EN: Keep the selected frame and installed breakpoint marks for one native resident.
# RU: Хранить выбранный кадр и метки установленных точек для одной задачи.
DisPoint: adt
{
    modulepath: string; # Exact loaded or declared module path, in hex.
    pc: int;            # Original Dis coordinate sent to the native owner.
    source: string;     # Canonical IDE source path if the map resolved it.
    line: int;          # Authored line for the marker and relocation.
    condition: string;  # Authored predicate, recompiled when the image changes.
};


# EN: Keep one resident's selected frame and admitted points.
# RU: Хранить выбранный кадр и подтверждённые точки одной задачи.
DisResident: adt
{
    pid: int; # Native resident in this debugger incarnation.
    frame: int; # Selected stack depth, zero at a new stop.
    depth: int; # Number of checked backtrace entries at stop.
    stop: string; # Copied native stop sequence for this stack.
    points: list of ref DisPoint; # Exact PCs and confirmed source coordinates.
};

Endpoint: adt
{
    target: ref Target; # Retained file path or descriptor pair while attached.
    pid: int; # Native Dis resident selected for inspection and controls.
    token: string; # Native Dis debugger session token.
    stop: string; # Exact Flash stop number or Dis instruction counter.
    offset: string; # Last inspected action offset.
    function: string; # The current AVM1 function or empty for a root block.
    sourceline: string; # Observed mapped Flash stop line, or nil.
    sourcelabel: string; # Authored SWD filename in UTF-8 hex at that stop.
    finishcontrol: int; # The Flash player accepts commands to leave a call.
    linecontrol: int; # The paired Flash player advertises source commands.
    observed: string; # Last sampled run state and stop identity.
    points: string; # Last complete counted source-point section received from .state.
    pointpartial: int; # The last section was truncated at its status budget.
    taskid: string; # Observed selection, including a worker that has retired.
    tasks: string; # Last sampled native task rows.
    reloadslot: int; # Inactive Dis image slot, or -1 without host authorization.
    disframe: string; # Last retained module and symbol coordinates.
    sourceepoch: string; # Last source index published for this Flash image.
    disframes: list of string; # Last retained frame coordinates per visited module.
    display: string; # Optional delegated FlashVM playback file for a Dis session.
    displaynative: int; # Supervisor can relay the clock command to its own paired player.
    displaymode: int; # Last acknowledged playback mode, or zero when unknown.
    displaystep: int; # Keep presentation parked during an instruction step.
    flashevents: ref Sys->FD; # Native deferred debugger event stream.
    disevents: int; # The supervisor advertises an independent change stream.
    distasks: int; # The supervisor advertises copied registry snapshots.
    disclockpid: int; # Live resident accepted by the native display relay.
    disgeneration: int; # Local key for frame requests across reloads.
    disresident: ref DisResident; # Selected resident's settings and last inspected stack.
    disresidents: list of ref DisResident; # Other resident settings in this incarnation.
    disimages: list of ref DisImage; # Loaded and declared file-backed modules for source lookup.
    discatalogrev: string; # Latest native catalog revision published to the source view.
    disrootimage: string; # Exact root module path in hex from the launch catalog.
    disconditions: int; # Native supervisor accepts compiled read-only operand plans.
    dispagecontext: string; # Current selected frame's source and function.
    dispages: list of ref DisPage; # Explicitly read array ranges grouped by resident and scope.
};

include "idedebug_flash.b";
include "idedebug_sources.b";
include "idedebug_dis.b";
include "idedebug_dis_tasks.b";
include "idedebug_dis_stack.b";
include "idedebug_dis_display.b";
include "idedebug_dis_points.b";
include "idedebug_dis_catalog.b";
include "idedebug_dis_condition.b";
include "idedebug_symbols.b";
include "idedebug_rebuild.b";
include "idedebug_rebuild_sources.b";
include "idedebug_local_reload.b";
include "idedebug_flash_project.b";
include "idedebug_profile.b";
include "idedebug_transport.b";


# EN: Parse a bounded decimal coordinate without allowing command delimiters.
# RU: Разобрать десятичное смещение без разделителей команд.
decimal(text: string): int
{
    if (len text == 0 || len text > 20) {
        return 0;
    }
    for (at := 0; at < len text; ++at) {
        if (text[at] < '0' || text[at] > '9') {
            return 0;
        }
    }
    return 1;
}


# EN: Connect and authenticate once before making the candidate visible.
# RU: Подключить и проверить новый маршрут до публикации состояния.
attach(target: ref Target, display: string, generation: int): ref Endpoint
{
    if (target == nil) {
        return nil;
    }
    endpoint := ref Endpoint;
    endpoint.target = target;
    endpoint.disgeneration = generation;
    pick route := target {
    Flash =>
        extent := len route.state;
        if (extent < 6 || route.state[extent-6:] != ".state") {
            return nil;
        }
        endpoint.flashevents = sys->open(route.state[:extent-6] + ".debug-events", Sys->OREAD);
        if (endpoint.flashevents == nil || !flashattach(route.state)) {
            return nil;
        }
    Dis =>
        # External interactive targets must provide their own notifications.
        # Внешняя интерактивная цель обязана предоставлять уведомления.
        if (route.localkey == "" && route.events == nil) {
            return nil;
        }
        if (!disattach(endpoint, route.commands, route.results, route.pid)) {
            return nil;
        }
        if (!endpoint.disevents) {
            return nil;
        }
        endpoint.display = disdisplaypath(display);
    }
    return endpoint;
}


# EN: Read copied target data, or return the initial disconnected panels.
# RU: Прочитать копии данных VM либо выдать состояние отключённых панелей.
inspect(endpoint: ref Endpoint, result: ref Reply, poll: int)
{
    result.stack = "";
    result.data = "";
    result.watch = nil;
    result.points = nil;
    result.pointpartial = 0;
    result.taskid = nil;
    result.tasks = nil;
    result.taskflags = 0;
    result.changed = 1;
    result.events = nil;
    result.eventkey = nil;
    if (endpoint == nil) {
        result.source = "No target attached.";
        result.stack = "Attach FlashVM or DisVM to view its call stack.";
        return;
    }
    result.attached = 1;
    result.capabilities = CanPause | CanRun | CanStep | CanBreak;
    pick route := endpoint.target {
    Flash =>
        flashinspect(endpoint, route.state, result, poll);
        if (result.attached) {
            result.events = endpoint.flashevents;
        }
    Dis =>
        disinspect(endpoint, route.commands, route.results, result, poll);
        if (result.attached && endpoint.disevents) {
            result.events = route.events;
            result.eventkey = route.localkey;
        }
    }
}


# EN: Send one control operation and reread its authoritative presentation.
# RU: Отправить одну команду и перечитать состояние из самой VM.
control(endpoint: ref Endpoint, request: Request, result: ref Reply): int
{
    if (endpoint == nil) {
        return Unsupported;
    }
    pick route := endpoint.target {
    Flash =>
        if (request.point == "instruction" && (request.operation == Step || request.operation == Next)) {
            return Unsupported;
        }
        if (request.operation == Symbols) {
            return flashsymbols(route.state, request.point);
        }
        return flashcontrol(endpoint, route.state, request.operation, request.point);
    Dis =>
        if (request.operation == PauseAll || request.operation == ContinueAll || request.operation == Symbols) {
            return Unsupported;
        }
        if (request.operation == WatchEdit) {
            (status, reason) := diswatchwrite(endpoint, route.commands, route.results, request.point);
            result.diagnostic = reason;
            return status;
        }
        if (request.operation == Break || request.operation == Clear) {
            (status, reason) := dissetpoint(endpoint, route.commands, route.results, request.operation, request.point);
            result.diagnostic = reason;
            return status;
        }
        return discontrol(endpoint, route.commands, route.results, request.operation, request.point);
    }
    return Unsupported;
}


# EN: Wait for an acknowledged local control's completion on its scoped cursor.
# The reader and session owner can wait simultaneously because revisions are not consumed.
# RU: Ждать завершения принятой локальной команды по курсору её области.
# Читатель и владелец сессии ждут независимо, ревизия не потребляется.
waitlocalstop(endpoint: ref Endpoint, result: ref Reply, operation: int, previous: string)
{
    runner := load Limboscript Limboscript->PATH;
    if (runner == nil) {
        return;
    }
    key := result.eventkey;
    cursor := runner->debugrecv(key, big 0, 0);
    started := sys->millisec();
    while (cursor > big 0) {
        # Capture cursor before inspecting: a later change remains observable.
        if (endpoint.stop != nil && (operation == Pause || result.reloaded || endpoint.stop != previous)) {
            return;
        }
        inspect(endpoint, result, 0);
        if (result.status != Ok || !result.attached ||
            (endpoint.stop != nil && (operation == Pause || result.reloaded || endpoint.stop != previous))) {
            return;
        }
        remaining := 200 - (sys->millisec() - started);
        if (remaining <= 0) {
            break;
        }
        cursor = runner->debugrecv(key, cursor, remaining);
    }
}


# EN: Serialize commands and retain their exact target until detach or shutdown.
# RU: Сериализовать запросы и удерживать точную VM до отключения либо завершения.
serve(epoch: int, requests: chan of Request)
{
    endpoint: ref Endpoint;
    generation := 0;
    for (;;) {
        request := <-requests;
        if (request.reply == nil) {
            continue;
        }
        result := ref Reply(request.id, epoch, Ok, 0, 0, nil, nil, nil, nil, nil,
            0, nil, 0, nil, nil, 0, 0, nil, nil, nil, nil, nil);
        previous := "";
        if (endpoint != nil) {
            previous = endpoint.stop;
        }
        if (request.epoch != epoch) {
            result.status = Stale;
        } else if (request.id < 0 || request.operation < Snapshot || request.operation > WatchEdit) {
            result.status = Invalid;
        } else if (request.operation == Profile) {
            profile(endpoint, request.target, result);
        } else if (request.operation == Transport) {
            transport(endpoint, request.target, result);
        } else if (request.operation == WatchPage) {
            watchpage(endpoint, request.point, result);
        } else if (request.operation == Attach) {
            if (request.target == nil) {
                result.status = Unsupported;
            } else if (endpoint != nil || (endpoint = attach(request.target, request.point, generation)) == nil) {
                result.status = Refused;
                if (request.target != nil) {
                    pick target := request.target {
                    Dis =>
                        if (target.localkey == "" && target.events == nil) {
                            result.diagnostic = "DisVM attachment requires a change notification stream.";
                        }
                    }
                }
            }
        } else if (request.operation == Detach || request.operation == Shutdown) {
            if (endpoint != nil) {
                generation = endpoint.disgeneration;
            }
            endpoint = nil;
        } else if (request.operation == Continue && request.point != "" &&
            (endpoint == nil || endpoint.stop == nil || request.point != "stop " + disstopkey(endpoint))) {
            result.status = Stale;
            result.diagnostic = "The selected Dis stop changed before Continue.";
        } else if (request.edits != nil && (request.operation == Continue || request.operation == Step ||
            request.operation == Next || request.operation == Finish || request.operation == ContinueAll)) {
            if (endpoint != nil && disdraft(endpoint)) {
                endpoint = rebuildlocal(endpoint, request, result);
            } else {
                rebuild(endpoint, request, result);
            }
        } else if (request.operation != Snapshot && request.operation != Poll) {
            result.status = control(endpoint, request, result);
        }
        if (request.epoch == epoch && request.operation != Profile && request.operation != Transport &&
            request.operation != WatchPage) {
            inspect(endpoint, result, request.operation == Poll);
            if (request.operation == Symbols && result.status != Ok) {
                result.diagnostic = "Select matching SWF and SWD files while the timeline is between stops.";
            }
            if (request.operation == Break || request.operation == Clear) {
                if (result.status == Ok) {
                    if (request.operation == Break) {
                        result.source += "\nBreakpoint set.";
                    } else {
                        result.source += "\nBreakpoint cleared.";
                    }
                } else if (result.status == Refused) {
                    result.source += "\nThe target rejected this breakpoint coordinate.";
                } else if (result.status == Unsupported) {
                    result.source += "\nThis target does not accept source breakpoints.";
                }
            }
            if (endpoint != nil && result.status == Ok &&
                (request.operation == Pause || request.operation == Step || request.operation == Next ||
                 request.operation == Finish)) {
                if (result.eventkey != nil) {
                    waitlocalstop(endpoint, result, request.operation, previous);
                } else {
                    for (i := 0; i < 20 && (endpoint.stop == nil ||
                        (request.operation != Pause && !result.reloaded && endpoint.stop == previous)); ++i) {
                        sys->sleep(10);
                        inspect(endpoint, result, 0);
                        if (result.status != Ok) {
                            break;
                        }
                    }
                }
            }
            if (result.diagnostic != nil) {
                result.source += "\n" + result.diagnostic;
            }
        }
        request.reply <-= *result;
        if (request.epoch == epoch && request.operation == Shutdown && result.status == Ok) {
            return;
        }
    }
}


# EN: Acquire one private channel and schedule its session owner.
# RU: Создать закрытый канал и запустить владельца отладочной сессии.
start(epoch: int): chan of Request
{
    if (epoch <= 0) {
        return nil;
    }
    sys = load Sys Sys->PATH;
    if (sys == nil) {
        return nil;
    }
    requests := chan[1] of Request; # Allow the desktop to enqueue a read and keep processing input.
    spawn serve(epoch, requests);
    return requests;
}


# EN: Publish the owner PID before waiting for requests so the desktop can cancel I/O on exit.
# RU: Опубликовать PID владельца до ожидания запросов, чтобы IDE могла отменить ввод-вывод.
trackeddebug(epoch: int, requests: chan of Request, control: Processctl, ready: chan of int)
{
    ready <-= control->pid();
    serve(epoch, requests);
}


# EN: Start a session with an owner identity scoped to the calling Dis resident.
# RU: Запустить сеанс с PID владельца, доступным вызывающему резиденту Dis.
starttracked(epoch: int): (chan of Request, int)
{
    if (epoch <= 0) {
        return (nil, 0);
    }
    sys = load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    if (sys == nil || control == nil) {
        return (nil, 0);
    }
    requests := chan[1] of Request;
    ready := chan of int;
    spawn trackeddebug(epoch, requests, control, ready);
    return (requests, <-ready);
}
