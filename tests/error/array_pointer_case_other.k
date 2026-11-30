// a pointer to an array of another element is no case of an Optional
// of a pointer to an array (#804): kc built this
let main():int32 {
    var v:[float64](2)
    var o:[int64](2)^? = &v
    return 0
}
// error: case 'some' of [i64](2)^? holds a [i64](2)^, and this is [f64](2)^
