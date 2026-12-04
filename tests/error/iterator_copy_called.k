// an Iterator's copy() is a member it has not, as kelvinc says it,
// where kc said an Iterator is not copied, with no place (#865)
let main():int32 {
    var it = Iterator($[0]) {
        let r = $0[0]
        if r > 3 { return none }
        $0[0] = r + 1
        return r
    }
    it.copy()
    return 0
}
// error: an Iterator has no member 'copy': see its properties and methods in documents/iterators.md
