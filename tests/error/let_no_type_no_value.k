// a let of no type and no value at the top level: the let's sentence at
// its name in both, its hint a var with a type, as a bare var is refused
// too, where kelvinc said expected ':' at the next line (#899)
let g
let main():int32 {
    return 0
}
// error: a let needs a value: write 'let g = ...', or 'var g:T' if it changes later
