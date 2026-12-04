// .isEmpty of a union with no such field: kelvinc's sentence in kc too,
// the union by its Kelvin name (#884)
union U { a:int64; b:float64 }
let main():int32 {
    let u:U = {1}
    println(u.isEmpty)
    return 0
}
// error: '.isEmpty' is a property of collections and iterators, and this is U
