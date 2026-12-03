// an Optional's Task has no text either: its .cstr is the sentence of
// a member it has not in both compilers, where kelvinc's C failed and
// kc said this member is not known (#863)
let fib(n:int64):int64 { return n < 2 ? n : fib(n - 1) + fib(n - 2) }
let main():int32 {
    let t = async fib(20)
    let o:Task<int64>? = t
    println(o!.cstr)
    return 0
}
// error: a Task has no member 'cstr': see its properties and methods in documents/tasks.md
