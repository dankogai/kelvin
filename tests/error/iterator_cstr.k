// an Iterator has no text: its .cstr is kelvinc's sentence of a member
// it has not, in both compilers, where kelvinc's C failed and kc said
// this member is not known (#862)
let main():int32 {
    var it = Iterator($[0]) {
        let r = $0[0]
        if r > 3 { return none }
        $0[0] = r + 1
        return r
    }
    let text = it.cstr
    println(text)
    return 0
}
// error: an Iterator has no member 'cstr': see its properties and methods in documents/iterators.md
