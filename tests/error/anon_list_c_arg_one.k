// error: a list is not a value here: write a compound literal, as in '(i32[3]){1, 2, 3}'; as a function with no parameters and no result, this would do nothing
// a list of one given to a C function is said at its one expression
// (#808), as kelvinc's: kc said it at its {
#import <string.h> as C
let main():int32 {
    var buf:[uint8](4);
    memcpy(buf, {'a'}, 1);
    return 0;
}
