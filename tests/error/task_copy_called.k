// a Task's copy() is a member it has not, as kelvinc says it, where kc
// said a Task is not copied, with no place (#865)
let fib(n:int64):int64 { return n < 2 ? n : fib(n - 1) + fib(n - 2) }
let main():int32 {
    let t = async fib(20)
    let u = t.copy()
    return 0
}
// error: a Task has no member 'copy': see its properties and methods in documents/tasks.md
