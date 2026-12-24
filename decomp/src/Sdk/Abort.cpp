#include "Sdk/Signal.hpp"
#include "Sdk/Stdlib.hpp"

int gAborting;

void fn_8004FE44() {
    fn_80052EC8(1);
    gAborting = 1;
    fn_8004FCB8(1);
}
