// an enumerator written as a call, v(i64): kelvinc's expected '}' in kc
// too, where kc built it and C refused its C (#880)
enum e { v(i64), w }
let main():int32 {
    println(1)
    return 0
}
// error: expected '}', found '('
