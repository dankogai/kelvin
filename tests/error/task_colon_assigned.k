// a Task<T> given to another by ':=': kelvinc's a Task is not copied in
// kc too, where kc said 'r' is a value (#880)
let work(n:i64):i64 { return n }
let main():int32 {
    let t = async work(1)
    let r:Task<i64> := t
    println(await r)
    return 0
}
// error: a Task is not copied: pass it on, or await it
