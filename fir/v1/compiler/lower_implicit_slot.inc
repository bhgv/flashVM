/* Copyright (c) 2027 bhgv
 * EN: Resolve an implicit instance field through the ordinary this path.
 * RU: Разрешать неявное поле экземпляра тем же путём, что и через this.
 */


/* EN: Locals and captured cells hide an implicit receiver, even before a load.
 * RU: Локальные и захваченные переменные скрывают поле ещё до чтения. */
static int implicit_slot(int name)
{
    return source_project_active() && bindings[name] < 0 && table_cells[name] < 0 &&
        table_bindings[name] == T_VOID && source_class_instance_slot(names[name]);
}


/* EN: Preserve the active namespace set for both reads and assignments.
 * RU: Сохранить открытые пространства имён при чтении и присваивании. */
static void implicit_path(int name, char *member)
{
    source_abc_path_start(name, member);
    source_abc_open_member(member);
}
