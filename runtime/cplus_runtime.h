#ifndef CPLUS_RUNTIME_H
#define CPLUS_RUNTIME_H

#include <stdint.h>
#include <stddef.h>
#ifdef _WIN32
#include <windows.h>
typedef HANDLE cp_thread_handle;
#else
#include <pthread.h>
typedef pthread_t cp_thread_handle;
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void *(*cp_task_fn)(void *);
typedef struct {
    cp_thread_handle thread;
    int started;
} cp_task;

void cp_print_i64(int64_t value);
void cp_print_bool(int value);
void cp_print_str(const char *value);
int cp_spawn(cp_task *task, cp_task_fn function);
int cp_await(cp_task *task);
void *cp_ffi_resolve(const char *library, const char *symbol);
void cp_ffi_abort(void);

#ifdef __cplusplus
}
#endif

#endif
