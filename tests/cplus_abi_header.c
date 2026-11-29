#include "cplus.h"

/* Compile-only ABI contract check; linking and ownership are tested separately. */
static char *(*run_source)(const char *) = cplus_run_source;
static char *(*list_games)(const char *) = cplus_list_games;
static void (*free_string)(char *) = cplus_free_string;

int main(void) {
    return run_source == 0 || list_games == 0 || free_string == 0;
}
