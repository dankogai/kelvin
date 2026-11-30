// a pointer to an array of another element is no element of an Array
// of pointers to arrays (#804), as kelvinc says it since #798: kc
// built this
let main():int32 {
    var v:[float64](2)
    var a:Array<[int64](2)^> = $[&v]
    return 0
}
// error: an element of Array<[i64](2)^> is a [i64](2)^, and this is [f64](2)^
