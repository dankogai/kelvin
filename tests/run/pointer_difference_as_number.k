// two pointers' difference is a number, and a pointer's sum the pointer
// (#795): `$[p - q]` of numbers, which kc refused, and u + 1 of a u8's
// array where a cstr goes, an Optional's too, text as the array is
let main():int32 {
    var b:[int64](4) = [1, 2, 3, 4]
    var p:int64^ := b + 3
    var q:int64^ := b
    var a:$[int64] = $[p - q]
    a += p - q
    var n:int64 = p - q
    var u:[uint8](4) = [65, 66, 67, 0]
    var c:cstr := u + 1
    var o:cstr? = u
    println(a[0], " ", a[1], " ", n, " ", p^, " ", c, " ", o!)
    return 0
}
// out: 3 3 3 4 BC ABC
