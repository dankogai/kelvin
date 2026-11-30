// a let's array is not borrowed by a pointer that may change its
// elements (#798), as kc says it: kelvinc built this
let main():int32 {
    let v:[float64](2) = [1.0, 2.0]
    let r:[float64](2)^ := &v
    return 0
}
// error: 'r' is a [f64](2)^, which may change what it borrows, and this is const [f64](2)^, a let's: write const in the type taken, or borrow a var
