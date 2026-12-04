// a Task's .bool, read, is a member it has not, as kc says it, where
// kelvinc's C failed, the user's answer (#864)
let fib(n:int64):int64 { return n < 2 ? n : fib(n - 1) + fib(n - 2) }
let main():int32 {
    let t = async fib(20)
    println(t.bool)
    return 0
}
// error: a Task has no member 'bool': see its properties and methods in documents/tasks.md
