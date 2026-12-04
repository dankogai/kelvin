// a keyword after '.' called, t.String() of a Task, names no member:
// kelvinc's sentence in kc too, where kc said a Task has no member
// 'String' (#867)
let fib(n:int64):int64 { return n < 2 ? n : fib(n - 1) + fib(n - 2) }
let main():int32 {
    let t = async fib(20)
    println(t.String())
    return 0
}
// error: expected a member or method name, found 'String'
