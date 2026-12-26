# Copyright (c) 2026 bhgv
# EN: Read a project-local declaration and print the value.
# RU: Прочитать объявление из своего проекта и вывести значение.
implement HelpProject;
include "sys.m";
include "value.m";

HelpProject: module {
    init: fn();
};


# EN: Load the system module and output the imported constant.
# RU: Загрузить системный модуль и вывести импортированную константу.
init()
{
    sys := load Sys Sys->PATH;
    sys->print("Project value: %d\n", Answer);
}
