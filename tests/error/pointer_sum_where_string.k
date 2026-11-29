// pointer arithmetic where a String is the element is the pointer it
// is, and no String (#795): kelvinc saw no type of it and built this,
// the pointer taken for text
let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    var a:$[String] = $[p + 1]
    return 0
}
// error: an element of Array<String> is a String, and this is i64^
