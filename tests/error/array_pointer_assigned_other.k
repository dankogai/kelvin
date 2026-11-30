// a pointer to an array assigned an array of another element (#798):
// built by both, a declaration's alone refused by kc
let main():int32 {
    var v:[float64](2)
    var r:[int64](2)^ := nowhere
    r := &v
    return 0
}
// error: 'r' is a [i64](2)^, and this is [f64](2)^
