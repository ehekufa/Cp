#ifndef CPLUS_H
#define CPLUS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Stable C ABI for embedding the C+ frontend/interpreter.
 *
 * All input strings must be NUL-terminated UTF-8. Returned strings are UTF-8,
 * allocated by libcplus, and must be released with cplus_free_string. The caller
 * must not free them with free(), delete[], or a language-specific allocator.
 * Error results are also returned as allocated strings prefixed with "Ошибка:".
 */
char *cplus_run_source(const char *source_utf8);
/* Re-execute a C+ UI program with a button id returned by button(id, label). */
char *cplus_run_source_with_event(const char *source_utf8, const char *event_id_utf8);
char *cplus_list_games(const char *main_source_utf8);
void cplus_free_string(char *value);

#ifdef __cplusplus
}
#endif

#endif /* CPLUS_H */
