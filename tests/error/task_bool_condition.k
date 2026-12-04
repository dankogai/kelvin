// a Task's .bool read as a condition is a member it has not in both,
// where kelvinc's C failed (#864, kept by the review #866)
let fib(n:int64):int64 { return n < 2 ? n : fib(n - 1) + fib(n - 2) }
let main():int32 {
    let t = async fib(20)
    if t.bool { println(1) }
    return 0
}
// error: a Task has no member 'bool': see its properties and methods in documents/tasks.md
