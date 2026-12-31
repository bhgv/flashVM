/* Copyright (c) 2026 bhgv
 * EN: Select the timed workloads of the AVM2 forward-region fixture.
 * RU: Выбирать измеряемые сценарии проверки прямых участков AVM2.
 */


/* EN: Run the workload from argc and argv, or return -1 for the checks.
 * RU: Выполнить сценарий из argc и argv или вернуть -1 для проверок. */
int run_region_benchmark(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return benchmark(Scalar, "13") && benchmark(Pow, "64") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-branches") == 0)
    {
        return benchmark(BranchTaken, "9") && benchmark(BranchFallthrough, "12") &&
            benchmark(PredicateTaken, "truestart") && benchmark(PredicateFallthrough, "false10") &&
            benchmark(PredicateNaNInverted, "falsestart") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-branch-chain") == 0)
    {
        return benchmark(BranchChain, "6") && benchmark(BranchChainOther, "15") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-explicit-branches") == 0)
    {
        return benchmark(RoutedTrue, "12:undefined:true") && benchmark(RoutedFalse, "undefined:9:false") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-explicit-chain") == 0)
    {
        return benchmark(RoutedChainTrue, "12:undefined:13:undefined:true:false") &&
            benchmark(RoutedChainFalse, "undefined:9:undefined:8:false:true") ? 0 : 1;
    }
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-explicit-chain") == 0)
    {
        return (std::strcmp(argv[2], "taken") == 0 ? benchmark(RoutedChainTrue, "12:undefined:13:undefined:true:false") :
                std::strcmp(argv[2], "other") == 0 && benchmark(RoutedChainFalse, "undefined:9:undefined:8:false:true")) ? 0 : 1;
    }
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-conditional-writes") == 0)
    {
        return (std::strcmp(argv[2], "first") == 0 ? benchmark(RoutedChainConflict, "12:undefined:13:undefined:true:false") :
                std::strcmp(argv[2], "second") == 0 && benchmark(RoutedChainConflictOther, "8:9:undefined:undefined:false:true")) ? 0 : 1;
    }
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-nested") == 0)
    {
        return (std::strcmp(argv[2], "taken") == 0 ? benchmark(NestedTaken, "12:undefined:12:true:true") :
                std::strcmp(argv[2], "skipped") == 0 && benchmark(NestedSkipped, "undefined:undefined:9:false:start")) ? 0 : 1;
    }
    return -1;
}
