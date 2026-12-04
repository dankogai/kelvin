// struct Pair<T> written in a function's body: kelvinc's sentence in kc
// too, the type by its Kelvin name, where kelvinc said 'var x:struct
// Pair' and kc expected ';' before 'Pair' (#884)
let main():int32 {
    struct Pair<T> { a: T }
    return 0
}
// error: declarations are written 'var name:type', as in 'var x:Pair'
