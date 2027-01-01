/* Copyright (c) 2027 bhgv
 * EN: Keep the three-mode warmed Array and Vector benchmarks together.
 * RU: Собирать здесь прогретые замеры Array и Vector в трёх режимах.
 */


/* EN: Run the requested timing option from argv, or report no match with -1.
 * RU: Выполнить замер из argv или вернуть -1 при отсутствии варианта. */
int container_timing(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-stored-branches") == 0)
    {
        const unsigned long calls = 2048;
        return measure(program(Typed, StoredBranch, 3, calls), "stored-vector-branch", "truekey2050", "2048 calls") &&
            measure(program(Array, StoredBranch, 3, calls), "stored-array-branch", "truekey2050", "2048 calls") &&
            measure(program(Array, StoredBranchReadMiss, 6, calls), "stored-array-miss", "truekey2050", "2048 calls") &&
            measure(program(Array, StoredBranchNaN, 3, calls), "stored-array-skip", "falsekey1", "2048 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-index-branches") == 0)
    {
        const unsigned long calls = 2048;
        return measure(program(Array, BranchReadTaken, 3, calls), "branch-array", "3", "2048 calls") &&
            measure(program(Typed, BranchReadFallthrough, 3, calls), "branch-vector", "1", "2048 calls") &&
            measure(program(Typed, BranchMovingChain, 64, calls), "varying-vector", "49", "2048 calls") &&
            measure(program(Array, BranchMovingChain, 64, calls), "varying-array", "49", "2048 calls") &&
            measure(program(Array, BranchMovingMiss, 6, calls), "varying-array-miss", "NaN", "2048 calls") &&
            measure(program(Typed, BranchStoreChain, 64, calls), "varying-vector-store", "9", "2048 calls") &&
            measure(program(Array, BranchStoreChain, 64, calls), "varying-array-store", "9", "2048 calls") &&
            measure(program(Array, BranchStoreReadMiss, 6, calls), "post-store-read-miss", "9", "2048 calls") &&
            measure(program(Typed, BranchComputed, 64, calls), "computed-vector-store", "50", "2048 calls") &&
            measure(program(Array, BranchComputed, 64, calls), "computed-array-store", "50", "2048 calls") &&
            measure(program(Array, BranchComputedReadMiss, 6, calls), "computed-read-miss", "2053", "2048 calls") &&
            measure(program(Typed, LinearUpdate, 3, calls), "staged-vector-store", "9", "2048 calls") &&
            measure(program(Array, LinearUpdate, 3, calls), "staged-array-store", "9", "2048 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return measure(program(Array, Read, 1024, 8), "Array read", "523776") &&
            measure(program(Array, Update, 1024, 8), "Array update", "1032") &&
            measure(program(Numbers, Read, 1024, 8), "Vector read", "523776") &&
            measure(program(Numbers, Update, 1024, 8), "Vector update", "1032") &&
            measure(program(Typed, Read, 1024, 8), "Typed Vector read", "523776") &&
            measure(program(Typed, Update, 1024, 8), "Typed Vector update", "1032") ? 0 : 1;
    }
    return -1;
}
