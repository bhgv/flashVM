# Copyright (c) 2026 bhgv
# EN: A standalone Limbo module for the help-editor workflow.
# RU: Самостоятельный модуль Limbo для проверки редактора справки.
implement HelpLimbo;
include "sys.m";

HelpLimbo: module {
    init: fn();
};


# EN: Load the system module and print the test marker.
# RU: Загрузить системный модуль и вывести маркер проверки.
init()
{
    sys := load Sys Sys->PATH;
    sys->print("HELP LIMBO RUN\n");
}
