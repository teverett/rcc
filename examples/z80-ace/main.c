// Clears the display file and prints a greeting - see ../../src/rt/ace/ace.h's own header
// comment for the Display RAM layout this writes straight into.
#include "../../src/rt/ace/ace.h"

int main() {
    ace_cls();
    ace_print("HELLO, WORLD!");
    return 0;
}
