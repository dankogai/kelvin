// error: expected ')', found '?'
// a parameter that no , or ) follows (#808): an Optional of a function
// type has no spelling, and its ? ends no parameter; kc read another
// parameter there, a parameter or a member says its type
let opt(f:()?) { }
let main():int32 {
    return 0
}
