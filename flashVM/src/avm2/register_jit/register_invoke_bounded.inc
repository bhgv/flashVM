/* Copyright (c) 2027 bhgv
 * EN: Lower exact same-script callstatic operands into a bounded scalar leaf.
 * RU: Переводить операнды точного callstatic текущего скрипта в ограниченный скалярный блок.
 */


/* EN: Borrow the caller's owned arguments by ordinal and inline its numerical
 * callees into one result. Keep bytes and metadata unchanged on rejection.
 * RU: Использовать аргументы вызывающего по номерам слотов. Встроить числовые
 * методы до общего результата. При отказе сохранить байты и метаданные. */
static bool try_bounded_call(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code, size_t pc,
                              register_x64::Bytes &bytes, size_t &scan_left, RegisterInvokeNumeric &numeric,
                              fvm_detail::vector<RegisterHome> &homes)
{
    const Instruction &op = code[pc];
    if (method.locals >= scan_left || !movie.methods[op.index].length)
    {
        return false;
    }
    scan_left -= method.locals;
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    RegisterLoop loop = RegisterLoop();
    loop.once = loop.returns = loop.binary64 = loop.bounded_calls = true;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    const size_t first = pc - op.arguments;
    RegisterOperand receiver;
    receiver.receiver = code[first - 1].index;
    state.stack.push_back(receiver);
    for (size_t i = first; i < pc; ++i)
    {
        if (!lower_register_scalar(state, code[i]) || state.stack.back().word == NoRegisterValue)
        {
            return false;
        }
    }
    if (!lower_register_call(state, op) || state.stack.size() != 1 || !register_scalar_operands(state, 1) ||
        !loop.borrows.empty())
    {
        return false;
    }
    const size_t result = register_inline_home(loop);
    loop.return_cell = result + 1;
    register_write(state, result, state.stack.back().word);
    fold_word_literals(loop);
    size_t words = 0;
    const size_t start = bytes.size();
    if (!register_x64::emit_bounded_call(loop, bytes, words, FVM_JIT_MAX_CODE_BYTES))
    {
        bytes.resize(start);
        return false;
    }
    const RegisterInvokeNumeric record = {start, words, loop.homes.size(), loop.inline_depth, loop.inline_bytes, 0, 0, 0};
    homes.swap(loop.homes);
    numeric = record;
    return true;
}
