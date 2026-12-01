// n.i is of an i64, and of a literal; of an i32 it is none: i64(k).i (#819)
let main():int32 {
    var k:i32 = 2
    println(k.i)
    return 0
}
// error: i32 has no member 'i'
