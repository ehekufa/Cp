#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "cplus_runtime.h"

#include <errno.h>
#include <stdatomic.h>
#include <time.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct cp_i64_array {
    int64_t *values;
    size_t length;
    size_t references;
    int manual;
    int freed;
};

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#include <pthread.h>
#endif

typedef struct cp_ffi_library { struct cp_ffi_library *next; char *path; void *handle; } cp_ffi_library;
static cp_ffi_library *cp_ffi_libraries;
#ifdef _WIN32
static SRWLOCK cp_ffi_lock = SRWLOCK_INIT;
#define CP_FFI_LOCK() AcquireSRWLockExclusive(&cp_ffi_lock)
#define CP_FFI_UNLOCK() ReleaseSRWLockExclusive(&cp_ffi_lock)
#else
static pthread_mutex_t cp_ffi_lock = PTHREAD_MUTEX_INITIALIZER;
#define CP_FFI_LOCK() pthread_mutex_lock(&cp_ffi_lock)
#define CP_FFI_UNLOCK() pthread_mutex_unlock(&cp_ffi_lock)
#endif

void cp_ffi_abort(void) {
    fputs("C+ FFI: unable to resolve symbol\n", stderr);
    abort();
}

void cp_missing_return(const char *function_name) {
    fprintf(stderr, "C+ function `%s` ended without returning a value\n", function_name ? function_name : "?");
    exit(1);
}

void *cp_ffi_resolve(const char *library, const char *symbol) {
    if (library == NULL || symbol == NULL) return NULL;
    CP_FFI_LOCK();
    void *handle = NULL;
    for (cp_ffi_library *item = cp_ffi_libraries; item != NULL; item = item->next) {
        if (strcmp(item->path, library) == 0) {
            handle = item->handle;
            break;
        }
    }
    if (handle == NULL) {
#ifdef _WIN32
        handle = (void *)LoadLibraryA(library);
#else
        handle = dlopen(library, RTLD_NOW | RTLD_LOCAL);
#endif
        if (handle != NULL) {
            cp_ffi_library *item = (cp_ffi_library *)malloc(sizeof(*item));
            const size_t length = strlen(library) + 1;
            char *path_copy = (char *)malloc(length);
            if (item == NULL || path_copy == NULL) {
                free(item);
                free(path_copy);
#ifdef _WIN32
                FreeLibrary((HMODULE)handle);
#else
                dlclose(handle);
#endif
                handle = NULL;
            } else {
                memcpy(path_copy, library, length);
                item->path = path_copy;
                item->handle = handle;
                item->next = cp_ffi_libraries;
                cp_ffi_libraries = item;
            }
        }
    }
    void *address = NULL;
    if (handle != NULL) {
#ifdef _WIN32
        address = (void *)GetProcAddress((HMODULE)handle, symbol);
#else
        address = dlsym(handle, symbol);
#endif
    }
    CP_FFI_UNLOCK();
    return address;
}

void cp_print_i64(int64_t value) {
    printf("%" PRId64 "\n", value);
}

void cp_print_f64(double value) {
    char text[64];
    uint64_t original_bits;
    memcpy(&original_bits, &value, sizeof(original_bits));
    for (int precision = 1; precision <= 17; ++precision) {
        if (snprintf(text, sizeof(text), "%.*g", precision, value) < 0) break;
        char *end = NULL;
        double parsed = strtod(text, &end);
        uint64_t parsed_bits;
        memcpy(&parsed_bits, &parsed, sizeof(parsed_bits));
        if (end != text && *end == '\0' && parsed_bits == original_bits) {
            puts(text);
            return;
        }
    }
    printf("%.17g\n", value);
}

void cp_print_bool(int value) {
    puts(value ? "true" : "false");
}

static int64_t cp_clock_raw_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER counter, frequency;
    if (!QueryPerformanceFrequency(&frequency) || !QueryPerformanceCounter(&counter) || frequency.QuadPart <= 0) return 0;
    return (int64_t)((counter.QuadPart / frequency.QuadPart) * 1000 +
                     ((counter.QuadPart % frequency.QuadPart) * 1000) / frequency.QuadPart);
#else
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0;
    return (int64_t)now.tv_sec * 1000 + (int64_t)now.tv_nsec / 1000000;
#endif
}

int64_t cp_now_ms(void) {
    static atomic_int_fast64_t start_ms = ATOMIC_VAR_INIT(-1);
    const int64_t now = cp_clock_raw_ms();
    int_fast64_t expected = -1;
    atomic_compare_exchange_strong(&start_ms, &expected, now);
    const int64_t start = atomic_load(&start_ms);
    return now >= start ? now - start : 0;
}

int64_t cp_elapsed_ms(int64_t start_ms) {
    const int64_t now = cp_now_ms();
    if (start_ms >= now) return 0;
    if (start_ms < 0 && now > INT64_MAX + start_ms) return INT64_MAX;
    return now - start_ms;
}

double cp_delta_seconds(int64_t start_ms) {
    return (double)cp_elapsed_ms(start_ms) / 1000.0;
}

double cp_random_f64(void) {
    static atomic_uint_fast64_t state = ATOMIC_VAR_INIT(0);
    uint_fast64_t current = atomic_load(&state);
    for (;;) {
        if (current == 0) {
            uint_fast64_t seed = (uint_fast64_t)cp_clock_raw_ms() ^ (uint_fast64_t)(uintptr_t)&state;
            if (seed == 0) seed = UINT64_C(0x9e3779b97f4a7c15);
            if (atomic_compare_exchange_weak(&state, &current, seed)) current = seed;
            continue;
        }
        uint_fast64_t next = current;
        next ^= next << 13;
        next ^= next >> 7;
        next ^= next << 17;
        if (atomic_compare_exchange_weak(&state, &current, next))
            return (double)(next >> 11) / 9007199254740992.0;
    }
}

static void cp_array_abort(const char *message) {
    fprintf(stderr, "C+ array: %s\n", message);
    exit(1);
}

static cp_i64_array *cp_array_create(size_t length, const int64_t *values, int manual) {
    cp_i64_array *array = (cp_i64_array *)calloc(1, sizeof(*array));
    if (!array) cp_array_abort("не удалось выделить заголовок массива");
    if (length > 0) {
        array->values = (int64_t *)calloc(length, sizeof(*array->values));
        if (!array->values) { free(array); cp_array_abort("не удалось выделить память массива"); }
        if (values) memcpy(array->values, values, length * sizeof(*values));
    }
    array->length = length;
    array->references = 1;
    array->manual = manual;
    return array;
}

cp_i64_array *cp_array_literal(size_t length, const int64_t *values) {
    if (length > 4096) cp_array_abort("литерал массива превышает 4096 элементов");
    return cp_array_create(length, values, 0);
}

cp_i64_array *cp_array_alloc(int64_t length) {
    if (length < 0 || length > 1000000) cp_array_abort("длина должна быть в диапазоне 0..1000000");
    return cp_array_create((size_t)length, NULL, 1);
}

static cp_i64_array *cp_array_checked(cp_i64_array *array) {
    if (!array) cp_array_abort("нулевой указатель на массив");
    if (array->freed) cp_array_abort("обращение к освобождённому массиву");
    return array;
}

int64_t cp_array_len(cp_i64_array *array) {
    return (int64_t)cp_array_checked(array)->length;
}

int64_t cp_array_get(cp_i64_array *array, int64_t index) {
    array = cp_array_checked(array);
    if (index < 0 || (uint64_t)index >= array->length) cp_array_abort("индекс вне границ массива");
    return array->values[index];
}

void cp_array_set(cp_i64_array *array, int64_t index, int64_t value) {
    array = cp_array_checked(array);
    if (index < 0 || (uint64_t)index >= array->length) cp_array_abort("индекс вне границ массива");
    array->values[index] = value;
}

void cp_array_release(cp_i64_array *array) {
    if (!array) return;
    if (array->references == 0) cp_array_abort("повторное освобождение массива");
    if (--array->references == 0) {
        free(array->values);
        free(array);
    }
}

void cp_array_assign(cp_i64_array **destination, cp_i64_array *source) {
    if (!destination) cp_array_abort("нулевой адрес переменной массива");
    source = cp_array_checked(source);
    if (source->references == SIZE_MAX) cp_array_abort("переполнение счётчика ссылок массива");
    ++source->references;
    cp_array_release(*destination);
    *destination = source;
}

void cp_array_take_assign(cp_i64_array **destination, cp_i64_array *source) {
    if (!destination) cp_array_abort("нулевой адрес переменной массива");
    source = cp_array_checked(source);
    cp_array_release(*destination);
    *destination = source;
}

void cp_array_free(cp_i64_array *array) {
    array = cp_array_checked(array);
    if (!array->manual) cp_array_abort("free принимает только alloc_array");
    free(array->values);
    array->values = NULL;
    array->length = 0;
    array->freed = 1;
}

void cp_array_free_owned(cp_i64_array *array) {
    cp_array_free(array);
    cp_array_release(array);
}

void cp_print_str(const char *value) {
    puts(value != NULL ? value : "null");
}

#ifdef _WIN32

typedef struct { cp_task_fn function; } cp_start_data;

static DWORD WINAPI cp_thread_entry(LPVOID context) {
    cp_start_data *start = (cp_start_data *)context;
    cp_task_fn function = start->function;
    free(start);
    function(NULL);
    return 0;
}

int cp_spawn(cp_task *task, cp_task_fn function) {
    if (task == NULL || function == NULL) {
        errno = EINVAL;
        perror("C+ spawn");
        return -1;
    }
    cp_start_data *start = (cp_start_data *)malloc(sizeof(cp_start_data));
    if (start == NULL) return -1;
    start->function = function;
    task->thread = CreateThread(NULL, 0, cp_thread_entry, start, 0, NULL);
    if (task->thread == NULL) {
        free(start);
        errno = EAGAIN;
        perror("C+ spawn");
        return -1;
    }
    task->started = 1;
    return 0;
}

int cp_await(cp_task *task) {
    if (task == NULL || !task->started) return 0;
    const DWORD result = WaitForSingleObject(task->thread, INFINITE);
    const BOOL closed = CloseHandle(task->thread);
    task->started = 0;
    if (result != WAIT_OBJECT_0 || !closed) {
        errno = EIO;
        perror("C+ await");
        return -1;
    }
    return 0;
}

#else

int cp_spawn(cp_task *task, cp_task_fn function) {
    if (task == NULL || function == NULL) {
        errno = EINVAL;
        perror("C+ spawn");
        return -1;
    }
    const int error = pthread_create(&task->thread, NULL, function, NULL);
    if (error != 0) {
        errno = error;
        perror("C+ spawn");
        return -1;
    }
    task->started = 1;
    return 0;
}

int cp_await(cp_task *task) {
    if (task == NULL || !task->started) return 0;
    const int error = pthread_join(task->thread, NULL);
    if (error != 0) {
        errno = error;
        perror("C+ await");
        return -1;
    }
    task->started = 0;
    return 0;
}

#endif
