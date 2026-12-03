// an Iterator's member it has not, called, is kelvinc's sentence in kc
// too, where kc said this method is not known (#862)
let main():int32 {
    var it = Iterator($[0]) {
        let r = $0[0]
        if r > 3 { return none }
        $0[0] = r + 1
        return r
    }
    println(it.peek())
    return 0
}
// error: an Iterator has no member 'peek': see its properties and methods in documents/iterators.md
