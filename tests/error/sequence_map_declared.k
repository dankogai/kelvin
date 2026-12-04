// s.map { ... } of a struct whose makeIterator gives no iterator, as a
// declaration's value: the sentence of a Sequence in kc as in kelvinc,
// where kc said 'm' needs a type (#881)
struct S { n:i32 }
let S.makeIterator():i32 { return 0 }
let main():int32 {
    let s:S = {1}
    let m = s.map { $0 * 2 }
    println(m)
    return 0
}
// error: a Sequence gives a fresh iterator by its makeIterator(), a let method that takes nothing and gives a value whose 'var next():T?' gives each value: write 'let S.makeIterator():I'
