// a struct with type parameters, which Kelvin has not: kelvinc's end
// of the statement before '<' in kc too, where kc expected '{' (#880)
struct Pair<T> { a: T }
let main():int32 {
    println(1)
    return 0
}
// error: expected ';' or a new line before '<'
