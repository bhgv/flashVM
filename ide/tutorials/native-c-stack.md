# C 2. Catch a type error

[Русский](native-c-stack.ru.md)

A text field supplies the string `"7"`. Should a drawing tool multiply a length by it? Our contract accepts two numbers only. Test a refusal and a successful call on the same context. This also catches implementations that leave a damaged stack after an error.

![Before push, index −1 selects 7. After push, it selects 42. Slot 2 still holds 7.](images/native-c-stack.svg)

## 1. Predict the indices

In `main.c` change the second check in `scale` to `rc = fvm_stack_checknumber(s, -1, &factor);`. A positive index counts from the bottom, starting at 1. A negative one counts from the current top, starting at −1. Zero is invalid. With exactly two arguments, 2 and −1 select the same value.

After a push, slot 2 still contains 7 but −1 selects 42. Read the factor before pushing temporary values or keep its positive index. Both `double` variables are copies.

## 2. Prove that text is rejected

Insert this helper before `main`. The string literal remains valid throughout the call. A failed conversion to an FVM_Value would fail the test too, so we can tell that the callback itself rejected the argument.

```c
/* EN: Check strict argument validation in the installed vm.
 * RU: Проверить строгий разбор аргументов в подготовленной vm. */
static int rejects_text(FVM_Context *vm)
{
    FVM_Value args[2];
    FVM_Value value;
    fvm_value_number(&args[0], 6);
    if (fvm_value_string(&args[1], "7") != FVM_OK)
    {
        return 0;
    }
    return fvm_call(vm, "scale", 2, args, &value) == FVM_INVALID_ARGUMENT;
}
```

Inside `main`, just after the line `if (install(vm) == FVM_OK &&`, insert the following line. Keep the original successful call and numeric check below it.

```c
            rejects_text(vm) &&
```

Run both checks from `native-lab/build`.

```sh
cmake --build . --target native-lesson
./native-lesson
```

**Checkpoint.** The one printed line still ends in 42. Temporarily replace `"7"` with `"seven"`. The test should pass again. Neither spelling is a Number. Restore `"7"` to keep the more revealing test.

**Experiment.** Temporarily change `return rc == FVM_OK ? 1 : rc;` to `return rc;`. The good call reports success but returns undefined because FVM_OK equals zero. The type check prevents a false pass. Restore the count before continuing. On a negative status, skip the output and return the error directly.

[Back · Host](native-c-start.md) · [Next · Properties](native-c-table.md) · [API · Result counts](native-c-api-callback.md) · [Stack operations](../../flashVM/doc/STACK_API.md) · [Types](../../flashVM/include/flashvm/value.h) · [Checks](../../flashVM/src/capi/stack_c.cpp)
