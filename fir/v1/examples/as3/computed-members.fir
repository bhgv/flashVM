FIR 1.0
// Copyright (c) 2026 bhgv
// EN: Store and read an Object property through a runtime key.
// RU: Записать и прочитать свойство Object по вычисляемому ключу.
module @computed_members
func @main() -> void {
^entry:
    %v0: any = as.global_get "Object"
    %v1: any = as.construct %v0
    %v2: string = const.string "value"
    %v3: f64 = const.f64 42
    %v4: as.args = as.arg %v2
    %v5: as.args = as.arg %v3, %v4
    as.member_put %v1, %v5
    %v6: any = as.member_get %v1, %v2
    trace %v6
    return
}
