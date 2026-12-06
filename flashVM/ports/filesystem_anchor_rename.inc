/* Copyright (c) 2026 bhgv
 * EN: Rename one sibling through the retained parent directory.
 * RU: Переименовывать запись через удерживаемый родительский каталог.
 */


/* EN: Request an atomic non-replacing rename on one borrowed directory.
 * RU: Запросить атомарное переименование без замены в данном каталоге. */
static FVM_Result fs_rename_sibling(int directory, const char *leaf, const char *name)
{
#if defined(__linux__) && defined(SYS_renameat2)
    const unsigned no_replace = 1U; /* Linux RENAME_NOREPLACE. */
    if (syscall(SYS_renameat2, directory, leaf, directory, name, no_replace) == 0)
    {
        return FVM_OK;
    }
#elif defined(__APPLE__) && defined(RENAME_EXCL)
    if (renameatx_np(directory, leaf, directory, name, RENAME_EXCL) == 0)
    {
        return FVM_OK;
    }
#else
    (void)directory;
    (void)leaf;
    (void)name;
    return FVM_UNSUPPORTED;
#endif
    return errno == ENOSYS || errno == EOPNOTSUPP ? FVM_UNSUPPORTED : FVM_ERROR;
}


/* EN: Validate the new basename and pin the containing directory through rename.
 * RU: Проверить новое имя и удерживать содержащий каталог до конца переименования. */
FVM_Result fvm_port_anchor_rename_at(FVM_PortAnchor *parent, const char *relative, const char *name)
{
    char leaf[FVM_ANCHOR_PATH_BYTES];
    int directory;
    FVM_Result result = FVM_INVALID_ARGUMENT;
    if (!parent || !fs_relative(relative) || !name || !*name || strchr(name, '/') ||
        !strcmp(name, ".") || !strcmp(name, "..") || !fs_name_valid(name))
    {
        return FVM_INVALID_ARGUMENT;
    }
    directory = fs_confined_parent(parent, relative, leaf);
    if (directory < 0)
    {
        return FVM_ERROR;
    }
    if (*leaf && strcmp(leaf, ".") && strcmp(leaf, ".."))
    {
        result = fs_rename_sibling(directory, leaf, name);
    }
    close(directory);
    return result;
}
