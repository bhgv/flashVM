/* Copyright (c) 2026 bhgv
 * EN: Expose FlashVM's caption menu through Win32 non-client mouse messages.
 * RU: Показать меню FlashVM по событиям мыши в системном заголовке Win32.
 */

static const wchar_t stage_caption_property[] = L"FlashVM.StageCaption"; /* HWND-local owner lookup. */

enum CaptionCommand
{
    CaptionLow = 1, /* Switch to unantialiased vector coverage. */
    CaptionMedium,  /* Select Medium quality. */
    CaptionHigh,    /* Select High quality. */
    CaptionBest,    /* Select Best quality. */
    CaptionAbout    /* Show information about this player. */
};


/* EN: Show the menu at the screen coordinates carried by a native caption event.
 * RU: Показать меню в экранных координатах события системного заголовка. */
static void show_stage_caption(FVM_DesktopWindow *view, LPARAM position)
{
    int command;
    HMENU menu = CreatePopupMenu();
    if (!menu)
    {
        return;
    }
    if (view->caption_show_menu)
    {
        HMENU quality = CreatePopupMenu();
        if (quality)
        {
            AppendMenuW(quality, MF_STRING, CaptionLow, L"Low");
            AppendMenuW(quality, MF_STRING, CaptionMedium, L"Medium");
            AppendMenuW(quality, MF_STRING, CaptionHigh, L"High");
            AppendMenuW(quality, MF_STRING, CaptionBest, L"Best");
            CheckMenuRadioItem(quality, CaptionLow, CaptionBest,
                CaptionLow + view->caption_quality, MF_BYCOMMAND);
            if (!AppendMenuW(menu, MF_POPUP, (UINT_PTR)quality, L"Quality"))
            {
                DestroyMenu(quality);
            }
            else
            {
                AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
            }
        }
    }
    AppendMenuW(menu, MF_STRING, CaptionAbout, L"About FlashVM");
    command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
        (short)LOWORD(position), (short)HIWORD(position), 0, view->caption_window, NULL);
    DestroyMenu(menu);
    if (command == CaptionAbout)
    {
        MessageBoxW(view->caption_window, L"FlashVM ActionScript player", L"About FlashVM", MB_OK | MB_ICONINFORMATION);
    }
    else if (command >= CaptionLow && command <= CaptionBest)
    {
        view->caption_command = command;
    }
}


/* EN: Consume only caption right-button transitions. Forward client input to SDL unchanged.
 * RU: Обработать только правую кнопку на заголовке. Передать события рабочей области в SDL. */
static LRESULT CALLBACK stage_caption_proc(HWND window, UINT message, WPARAM hit, LPARAM data)
{
    FVM_DesktopWindow *view = (FVM_DesktopWindow *)GetPropW(window, stage_caption_property);
    if (!view)
    {
        return DefWindowProcW(window, message, hit, data);
    }
    if (hit == HTCAPTION && (message == WM_NCRBUTTONDOWN || message == WM_NCRBUTTONUP))
    {
        if (message == WM_NCRBUTTONUP)
        {
            show_stage_caption(view, data);
        }
        return 0;
    }
    return CallWindowProcW(view->caption_original, window, message, hit, data);
}


/* EN: Attach to the borrowed native window when SDL is using its Windows backend.
 * RU: Подключиться к заимствованному окну при использовании бэкенда SDL для Windows. */
static void attach_stage_caption(FVM_DesktopWindow *view)
{
    SDL_SysWMinfo info;
    HWND window;
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(view->window, &info) || info.subsystem != SDL_SYSWM_WINDOWS)
    {
        return;
    }
    window = info.info.win.window;
    if (SetPropW(window, stage_caption_property, (HANDLE)view))
    {
        view->caption_original = (WNDPROC)SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)stage_caption_proc);
        if (view->caption_original)
        {
            view->caption_window = window;
            view->caption_show_menu = 1;
            view->caption_quality = FVM_STAGE_QUALITY_HIGH;
        }
        else
        {
            RemovePropW(window, stage_caption_property);
        }
    }
}


/* EN: Restore SDL's procedure before disposing of the owned window and view.
 * RU: Восстановить обработчик SDL перед освобождением окна и представления. */
static void detach_stage_caption(FVM_DesktopWindow *view)
{
    if (view->caption_window)
    {
        SetWindowLongPtrW(view->caption_window, GWLP_WNDPROC, (LONG_PTR)view->caption_original);
        RemovePropW(view->caption_window, stage_caption_property);
    }
}


/* EN: Exchange copied menu state with the current context on its owner loop.
 * RU: Обменяться состоянием меню с текущим контекстом в потоке-владельце. */
static FVM_Result sync_stage_caption(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_StageLayout layout;
    FVM_Result result = fvm_stage_get_layout(context, 1, 1, 1, 1, &layout);
    if (result != FVM_OK)
    {
        return result;
    }
    view->caption_show_menu = layout.show_menu;
    if (view->caption_command)
    {
        FVM_StageQuality quality = (FVM_StageQuality)(view->caption_command - CaptionLow);
        view->caption_command = 0;
        result = fvm_stage_set_quality(context, quality);
        if (result == FVM_OK)
        {
            result = fvm_stage_request_update(context);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return fvm_stage_get_quality(context, &view->caption_quality);
}
