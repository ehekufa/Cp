#include "ran.h"

/* Compile-only ABI contract check; linking and ownership are tested separately. */
static char *(*run_source)(const char *) = ran_run_source;
static char *(*load_project_source)(const char *) = ran_load_project_source;
static char *(*list_games)(const char *) = ran_list_games;
static void (*free_string)(char *) = ran_free_string;

int main(void) {
    return run_source == 0 || load_project_source == 0 || list_games == 0 || free_string == 0;
}
