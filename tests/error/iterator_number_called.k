// an Iterator's number word called, it.f64(), is a member it has not,
// as kc says it, where kelvinc said '.f64' takes no arguments, the
// user's answer (#864)
let main():int32 {
    var it = Iterator($[0]) {
        let r = $0[0]
        if r > 3 { return none }
        $0[0] = r + 1
        return r
    }
    println(it.f64())
    return 0
}
// error: an Iterator has no member 'f64': see its properties and methods in documents/iterators.md
