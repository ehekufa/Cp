#ifndef RAN_H
#define RAN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Stable C ABI for embedding the Ran frontend/interpreter.
 *
 * All input strings must be NUL-terminated UTF-8. Returned strings are UTF-8,
 * allocated by libran, and must be released with ran_free_string. The caller
 * must not free them with free(), delete[], or a language-specific allocator.
 * Error results are also returned as allocated strings prefixed with "Ошибка:".
 */
char *ran_run_source(const char *source_utf8);
/* Re-execute a Ran UI program with a button id returned by button(id, label). */
char *ran_run_source_with_event(const char *source_utf8, const char *event_id_utf8);
/* Load a Ran entry file and expand local .rh/.rn imports relative to the project root. */
char *ran_load_project_source(const char *path_utf8);
char *ran_list_games(const char *main_source_utf8);
void ran_free_string(char *value);

#ifdef __cplusplus
}
#endif

#endif /* RAN_H */
