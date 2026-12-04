// a Task's address given to a Task<T> by ':=': kelvinc's sentence of
// the value's type in kc too, where kc said 'r' is a value (#880)
let work(n:i64):i64 { return n }
let main():int32 {
    let t = async work(1)
    let r:Task<i64> := &t
    println(await t)
    return 0
}
// error: 'r' is a Task<i64>, and this is const Task<i64>^
