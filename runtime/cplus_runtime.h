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

typedef struct cp_i64_array cp_i64_array;

void cp_print_i64(int64_t value);
void cp_print_f64(double value);
void cp_print_bool(int value);
void cp_print_str(const char *value);
double cp_random_f64(void);
int64_t cp_now_ms(void);
int64_t cp_elapsed_ms(int64_t start_ms);
double cp_delta_seconds(int64_t start_ms);
cp_i64_array *cp_array_literal(size_t length, const int64_t *values);
cp_i64_array *cp_array_alloc(int64_t length);
int64_t cp_array_len(cp_i64_array *array);
int64_t cp_array_get(cp_i64_array *array, int64_t index);
void cp_array_set(cp_i64_array *array, int64_t index, int64_t value);
void cp_array_assign(cp_i64_array **destination, cp_i64_array *source);
void cp_array_take_assign(cp_i64_array **destination, cp_i64_array *source);
void cp_array_release(cp_i64_array *array);
void cp_array_free(cp_i64_array *array);
void cp_array_free_owned(cp_i64_array *array);
int cp_spawn(cp_task *task, cp_task_fn function);
int cp_await(cp_task *task);
void *cp_ffi_resolve(const char *library, const char *symbol);
void cp_ffi_abort(void);
void cp_missing_return(const char *function_name);

#ifdef __cplusplus
}
#endif

#endif
