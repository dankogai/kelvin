// zeros as a Dictionary literal's value: the [ is a list's there, and
// i64 a type (#804), as kelvinc reads it: C's error of kc's C
let main():int32 {
    var d:${String: int64^} = ${"k": [int64](2)}
    return 0
}
// error: 'i64' is a type; convert a value with i64(v) or v as i64
