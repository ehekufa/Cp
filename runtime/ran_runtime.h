#ifndef RAN_RUNTIME_H
#define RAN_RUNTIME_H

#include <stdint.h>
#include <stddef.h>
#ifdef _WIN32
#include <windows.h>
typedef HANDLE rn_thread_handle;
#else
#include <pthread.h>
typedef pthread_t rn_thread_handle;
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void *(*rn_task_fn)(void *);
typedef struct {
    rn_thread_handle thread;
    int started;
} rn_task;

typedef struct rn_i64_array rn_i64_array;

void rn_print_i64(int64_t value);
void rn_print_f64(double value);
void rn_print_bool(int value);
void rn_print_str(const char *value);
double rn_random_f64(void);
int64_t rn_now_ms(void);
int64_t rn_elapsed_ms(int64_t start_ms);
double rn_delta_seconds(int64_t start_ms);
rn_i64_array *rn_array_literal(size_t length, const int64_t *values);
rn_i64_array *rn_array_alloc(int64_t length);
int64_t rn_array_len(rn_i64_array *array);
int64_t rn_array_get(rn_i64_array *array, int64_t index);
void rn_array_set(rn_i64_array *array, int64_t index, int64_t value);
void rn_array_assign(rn_i64_array **destination, rn_i64_array *source);
void rn_array_take_assign(rn_i64_array **destination, rn_i64_array *source);
void rn_array_release(rn_i64_array *array);
void rn_array_free(rn_i64_array *array);
void rn_array_free_owned(rn_i64_array *array);
int rn_spawn(rn_task *task, rn_task_fn function);
int rn_await(rn_task *task);
void *rn_ffi_resolve(const char *library, const char *symbol);
void rn_ffi_abort(void);
void rn_missing_return(const char *function_name);

#ifdef __cplusplus
}
#endif

#endif
