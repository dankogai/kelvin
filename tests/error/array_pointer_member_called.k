// an Array's member called through a pointer says the member is read
// through the pointer, in both compilers (#854, #855)
let main():int32 {
    var a = Array<int64>()
    a.append(1)
    let r := &a
    println(r.first())
    return 0
}
// error: '.first' of Array<i64>^, a pointer: its member is 'r^.first'
