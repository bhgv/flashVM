/* Copyright (c) 2026 bhgv
 * EN: Headless mixed-profile GameInput regression entrypoint.
 * RU: Вход headless-проверки GameInput со смешанными профилями.
 */
/* EN: Both VM modes, mixed roots, exact version/cap combinations.
 * RU: Оба движка, смешанные корни, точные сочетания версий/потолков. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if(fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const unsigned char versions[]={20,21,24};
    const FVM_AVM2ApiProfile profiles[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_7,FVM_AVM2_API_FP11_8,FVM_AVM2_API_FP13};
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for(size_t v=0;v<sizeof(versions)/sizeof(*versions);++v)
    {
        for(size_t p=0;p<sizeof(profiles)/sizeof(*profiles);++p)
        {
            for(size_t m=0;m<sizeof(modes)/sizeof(*modes);++m)
            {
                for(unsigned int order=0;order<2;++order)
                {
                    FVM_Context *context=0;
                    FVM_ExecutionStats stats;
                    stats.struct_size=sizeof(stats);
                    const bool pass=fvm_context_create(runtime,&context)==FVM_OK &&
                        fvm_execution_set_mode(context,modes[m],0)==FVM_OK &&
                        fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
                        run(context,versions[v],order!=0,profiles[p]) && fvm_gc_collect(context,0)==FVM_OK &&
                        fvm_execution_get_stats(context,&stats)==FVM_OK && (modes[m]==FVM_EXECUTION_JIT && fvm_jit_available()?
                            stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
                    std::printf("GameInput SWF%u profile=%d mode=%d modernRoot=%u %s\n",versions[v],profiles[p],modes[m],order,pass?"PASS":"FAIL");
                    ok=ok&&pass;
                    fvm_context_destroy(context);
                }
            }
        }
    }
#ifdef FVM_TEST_SDL_GAME_INPUT
    const int sdl_status = ok ? run_sdl_suite(runtime) : 1;
    fvm_runtime_destroy(runtime);
    return sdl_status;
#else
    fvm_runtime_destroy(runtime);
    return ok?0:1;
#endif
}
