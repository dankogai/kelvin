// a [ inside $[ is an Array's in turn (#64), so $[[i64](2)^] has a
// count in an Array's type (#804), as kelvinc reads it: kc read a
// pointer to an array and built this; it is written Array<[i64](2)^>
let main():int32 {
    var a:$[[int64](2)^] = $[]
    return 0
}
// error: an Array grows, and has no count in its type: write $[[i64]], and give the elements or a count where it is made
