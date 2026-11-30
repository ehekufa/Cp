#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "ran_runtime.h"

#include <errno.h>
#include <stdatomic.h>
#include <time.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct rn_i64_array {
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
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

typedef struct rn_ffi_library { struct rn_ffi_library *next; char *path; void *handle; } rn_ffi_library;
static rn_ffi_library *rn_ffi_libraries;
#ifdef _WIN32
static SRWLOCK rn_ffi_lock = SRWLOCK_INIT;
#define RN_FFI_LOCK() AcquireSRWLockExclusive(&rn_ffi_lock)
#define RN_FFI_UNLOCK() ReleaseSRWLockExclusive(&rn_ffi_lock)
#else
static pthread_mutex_t rn_ffi_lock = PTHREAD_MUTEX_INITIALIZER;
#define RN_FFI_LOCK() pthread_mutex_lock(&rn_ffi_lock)
#define RN_FFI_UNLOCK() pthread_mutex_unlock(&rn_ffi_lock)
#endif

void rn_ffi_abort(void) {
    fputs("Ran FFI: unable to resolve symbol\n", stderr);
    abort();
}

void rn_missing_return(const char *function_name) {
    fprintf(stderr, "Ran function `%s` ended without returning a value\n", function_name ? function_name : "?");
    exit(1);
}

void *rn_ffi_resolve(const char *library, const char *symbol) {
    if (library == NULL || symbol == NULL) return NULL;
    RN_FFI_LOCK();
    void *handle = NULL;
    for (rn_ffi_library *item = rn_ffi_libraries; item != NULL; item = item->next) {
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
            rn_ffi_library *item = (rn_ffi_library *)malloc(sizeof(*item));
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
                item->next = rn_ffi_libraries;
                rn_ffi_libraries = item;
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
    RN_FFI_UNLOCK();
    return address;
}

_Noreturn void rn_i64_overflow(void) {
    fputs("Singularity runtime: i64 overflow\n", stderr);
    exit(1);
}

_Noreturn void rn_i64_div_zero(void) {
    fputs("Singularity runtime: i64 division by zero\n", stderr);
    exit(1);
}

int64_t rn_i64_neg(int64_t value) {
    if (value == INT64_MIN) rn_i64_overflow();
    return -value;
}

int64_t rn_i64_add(int64_t left, int64_t right) {
    if ((right > 0 && left > INT64_MAX - right) || (right < 0 && left < INT64_MIN - right)) rn_i64_overflow();
    return left + right;
}

int64_t rn_i64_sub(int64_t left, int64_t right) {
    if ((right < 0 && left > INT64_MAX + right) || (right > 0 && left < INT64_MIN + right)) rn_i64_overflow();
    return left - right;
}

int64_t rn_i64_mul(int64_t left, int64_t right) {
    if ((left > 0 && ((right > 0 && left > INT64_MAX / right) || (right < 0 && right < INT64_MIN / left))) ||
        (left < 0 && ((right > 0 && left < INT64_MIN / right) || (right < 0 && left < INT64_MAX / right)))) rn_i64_overflow();
    return left * right;
}

int64_t rn_i64_div(int64_t left, int64_t right) {
    if (right == 0) rn_i64_div_zero();
    if (left == INT64_MIN && right == -1) rn_i64_overflow();
    return left / right;
}

void rn_print_i64(int64_t value) {
    printf("%" PRId64 "\n", value);
}

void rn_print_f64(double value) {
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

void rn_print_bool(int value) {
    puts(value ? "true" : "false");
}

static int64_t rn_clock_raw_ms(void) {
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

int64_t rn_now_ms(void) {
    static atomic_int_fast64_t start_ms = ATOMIC_VAR_INIT(-1);
    const int64_t now = rn_clock_raw_ms();
    int_fast64_t expected = -1;
    atomic_compare_exchange_strong(&start_ms, &expected, now);
    const int64_t start = atomic_load(&start_ms);
    return now >= start ? now - start : 0;
}

int64_t rn_elapsed_ms(int64_t start_ms) {
    const int64_t now = rn_now_ms();
    if (start_ms >= now) return 0;
    if (start_ms < 0 && now > INT64_MAX + start_ms) return INT64_MAX;
    return now - start_ms;
}

double rn_delta_seconds(int64_t start_ms) {
    return (double)rn_elapsed_ms(start_ms) / 1000.0;
}

double rn_random_f64(void) {
    static atomic_uint_fast64_t state = ATOMIC_VAR_INIT(0);
    uint_fast64_t current = atomic_load(&state);
    for (;;) {
        if (current == 0) {
            uint_fast64_t seed = (uint_fast64_t)rn_clock_raw_ms() ^ (uint_fast64_t)(uintptr_t)&state;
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

static atomic_size_t rn_live_manual_arrays = ATOMIC_VAR_INIT(0);
static atomic_int rn_leak_hook_installed = ATOMIC_VAR_INIT(0);

static void rn_check_leaks_on_exit(void) {
    const char *flag = getenv("RAN_CHECK_LEAKS");
    if (!flag || strcmp(flag, "1") != 0) return;
    const size_t leaked = atomic_load(&rn_live_manual_arrays);
    if (leaked > 0) {
        fprintf(stderr, "Ran leak detector: %zu unfreed alloc_array allocation(s) — add free(...) or defer free(...)\n", leaked);
        _Exit(1);
    }
}

static void rn_array_abort(const char *message) {
    fprintf(stderr, "Ran array: %s\n", message);
    exit(1);
}

static rn_i64_array *rn_array_create(size_t length, const int64_t *values, int manual) {
    rn_i64_array *array = (rn_i64_array *)calloc(1, sizeof(*array));
    if (!array) rn_array_abort("не удалось выделить заголовок массива");
    if (length > 0) {
        array->values = (int64_t *)calloc(length, sizeof(*array->values));
        if (!array->values) { free(array); rn_array_abort("не удалось выделить память массива"); }
        if (values) memcpy(array->values, values, length * sizeof(*values));
    }
    array->length = length;
    array->references = 1;
    array->manual = manual;
    return array;
}

rn_i64_array *rn_array_literal(size_t length, const int64_t *values) {
    if (length > 4096) rn_array_abort("литерал массива превышает 4096 элементов");
    return rn_array_create(length, values, 0);
}

rn_i64_array *rn_array_alloc(int64_t length) {
    if (length < 0 || length > 1000000) rn_array_abort("длина должна быть в диапазоне 0..1000000");
    if (atomic_exchange(&rn_leak_hook_installed, 1) == 0) {
        atexit(rn_check_leaks_on_exit);
    }
    rn_i64_array *array = rn_array_create((size_t)length, NULL, 1);
    atomic_fetch_add(&rn_live_manual_arrays, 1);
    return array;
}

static rn_i64_array *rn_array_checked(rn_i64_array *array) {
    if (!array) rn_array_abort("нулевой указатель на массив");
    if (array->freed) rn_array_abort("обращение к освобождённому массиву");
    return array;
}

int64_t rn_array_len(rn_i64_array *array) {
    return (int64_t)rn_array_checked(array)->length;
}

int64_t rn_array_get(rn_i64_array *array, int64_t index) {
    array = rn_array_checked(array);
    if (index < 0 || (uint64_t)index >= array->length) rn_array_abort("индекс вне границ массива");
    return array->values[index];
}

void rn_array_set(rn_i64_array *array, int64_t index, int64_t value) {
    array = rn_array_checked(array);
    if (index < 0 || (uint64_t)index >= array->length) rn_array_abort("индекс вне границ массива");
    array->values[index] = value;
}

void rn_array_release(rn_i64_array *array) {
    if (!array) return;
    if (array->references == 0) rn_array_abort("повторное освобождение массива");
    if (--array->references == 0) {
        free(array->values);
        free(array);
    }
}

void rn_array_retain(rn_i64_array *array) {
    if (!array) return;
    if (array->references == SIZE_MAX) rn_array_abort("переполнение счётчика ссылок массива");
    ++array->references;
}

void rn_array_assign(rn_i64_array **destination, rn_i64_array *source) {
    if (!destination) rn_array_abort("нулевой адрес переменной массива");
    rn_array_retain(rn_array_checked(source));
    rn_array_release(*destination);
    *destination = source;
}

void rn_array_take_assign(rn_i64_array **destination, rn_i64_array *source) {
    if (!destination) rn_array_abort("нулевой адрес переменной массива");
    source = rn_array_checked(source);
    rn_array_release(*destination);
    *destination = source;
}

void rn_array_free(rn_i64_array *array) {
    array = rn_array_checked(array);
    if (!array->manual) rn_array_abort("free принимает только alloc_array");
    atomic_fetch_sub(&rn_live_manual_arrays, 1);
    free(array->values);
    array->values = NULL;
    array->length = 0;
    array->freed = 1;
}

void rn_array_free_owned(rn_i64_array *array) {
    rn_array_free(array);
    rn_array_release(array);
}

static _Noreturn void rn_byte_error(const char *operation, const char *reason) {
    fprintf(stderr, "%s: %s\n", operation, reason);
    exit(1);
}

static _Noreturn void rn_byte_io_error(const char *operation, const char *path, int cause) {
    fprintf(stderr, "%s `%s`: %s\n", operation, path, strerror(cause ? cause : EIO));
    exit(1);
}

static FILE *rn_open_bytes(const char *path, int writing) {
#ifdef _WIN32
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    if (length <= 0) { errno = EINVAL; return NULL; }
    if ((size_t)length > SIZE_MAX / sizeof(wchar_t)) { errno = ENOMEM; return NULL; }
    wchar_t *wide_path = (wchar_t *)malloc((size_t)length * sizeof(*wide_path));
    if (!wide_path) { errno = ENOMEM; return NULL; }
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide_path, length)) {
        free(wide_path);
        errno = EINVAL;
        return NULL;
    }
    FILE *file = _wfopen(wide_path, writing ? L"wb" : L"rb");
    const int cause = errno;
    free(wide_path);
    errno = cause;
    return file;
#else
    return fopen(path, writing ? "wb" : "rb");
#endif
}

int64_t rn_text_byte_len(const char *text) {
    return (int64_t)strlen(text);
}

int64_t rn_text_copy_bytes(rn_i64_array *buffer, int64_t offset, const char *text, int release_buffer) {
    buffer = rn_array_checked(buffer);
    const size_t size = strlen(text);
    if (offset < 0 || (uint64_t)offset > buffer->length || size > buffer->length - (size_t)offset)
        rn_byte_error("text_copy_bytes", "недостаточно места в буфере");
    for (size_t i = 0; i < size; ++i) buffer->values[(size_t)offset + i] = (unsigned char)text[i];
    if (release_buffer) rn_array_release(buffer);
    return offset + (int64_t)size;
}

int64_t rn_read_bytes_into(const char *path, rn_i64_array *buffer, int release_buffer) {
    const char *operation = "read_bytes_into";
    if (!path[0]) rn_byte_error(operation, "путь пуст");
    buffer = rn_array_checked(buffer);
    const size_t capacity = buffer->length;
    unsigned char *bytes = (unsigned char *)malloc(capacity + 1);
    if (!bytes) rn_byte_error(operation, "не удалось выделить память");
    FILE *file = rn_open_bytes(path, 0);
    if (!file) { const int cause = errno; free(bytes); rn_byte_io_error(operation, path, cause); }
    const size_t length = fread(bytes, 1, capacity + 1, file);
    const int read_error = ferror(file) ? (errno ? errno : EIO) : 0;
    const int close_failed = fclose(file);
    if (read_error || close_failed) { const int cause = read_error ? read_error : errno; free(bytes); rn_byte_io_error(operation, path, cause); }
    if (length > capacity) { free(bytes); rn_byte_error(operation, "недостаточно места в буфере"); }
    for (size_t i = 0; i < length; ++i) buffer->values[i] = bytes[i];
    free(bytes);
    if (release_buffer) rn_array_release(buffer);
    return (int64_t)length;
}

/* Load a regular project file under the working directory, without following
 * links. The compiler controls module identity/order; this only does I/O. */
static FILE *rn_open_source(char *path) {
#ifdef _WIN32
    // Reject junctions/reparse points and do not allow devices or directories.
    for (char *cursor = path; ; ++cursor) {
        if (*cursor != '/' && *cursor != '\0') continue;
        const char saved = *cursor;
        *cursor = '\0';
        const DWORD attrs = GetFileAttributesA(path);
        *cursor = saved;
        if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DEVICE))) return NULL;
        if (((attrs & FILE_ATTRIBUTE_DIRECTORY) != 0) != (saved == '/')) return NULL;
        if (!saved) return rn_open_bytes(path, 0);
    }
#else
    int parent = AT_FDCWD;
    char *component = path;
    for (char *cursor = path; ; ++cursor) {
        if (*cursor != '/' && *cursor != '\0') continue;
        const char saved = *cursor;
        *cursor = '\0';
        const int flags = O_RDONLY | O_NOFOLLOW | O_CLOEXEC | (saved ? O_DIRECTORY : O_NONBLOCK);
        const int opened = openat(parent, component, flags);
        *cursor = saved;
        if (parent != AT_FDCWD) close(parent);
        if (opened < 0) return NULL;
        if (!saved) {
            struct stat info;
            FILE *file = NULL;
            if (fstat(opened, &info) == 0 && S_ISREG(info.st_mode)) file = fdopen(opened, "rb");
            if (!file) close(opened);
            return file;
        }
        parent = opened;
        component = cursor + 1;
    }
#endif
}

int64_t rn_read_source_into(rn_i64_array *path_bytes, int64_t length, rn_i64_array *buffer, int64_t offset, int release_mask) {
    path_bytes = rn_array_checked(path_bytes);
    buffer = rn_array_checked(buffer);
    char path[241];
    int64_t result = -1;
    if (length < 1 || length > 240 || (uint64_t)length > path_bytes->length) goto done;
    size_t segment = 0;
    for (int64_t i = 0; i < length; ++i) {
        const int64_t c = path_bytes->values[i];
        const int letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        if (c == '/') {
            if (segment == 0 || path[i - 1] == '.') goto done;
            segment = 0;
        } else {
            if (!letter && !(c >= '0' && c <= '9') && c != '_' && c != '-' && c != '.') goto done;
            if (segment == 0 && c == '.') goto done;
            ++segment;
        }
        path[i] = (char)c;
    }
    if (segment == 0 || path[length - 1] == '.') goto done;
    path[length] = '\0';
    if (offset < 0 || (uint64_t)offset > buffer->length) { result = -2; goto done; }
    FILE *file = rn_open_source(path);
    if (file) {
        const size_t capacity = buffer->length - (size_t)offset;
        unsigned char *bytes = (unsigned char *)malloc(capacity + 1);
        if (bytes) {
            const size_t count = fread(bytes, 1, capacity + 1, file);
            const int failed = ferror(file);
            const int close_failed = fclose(file);
            if (!failed && !close_failed) {
                if (count > capacity) result = -2;
                else {
                    for (size_t i = 0; i < count; ++i) buffer->values[(size_t)offset + i] = bytes[i];
                    result = (int64_t)count;
                }
            }
            free(bytes);
        } else fclose(file);
    }
done:
    if (release_mask & 1) rn_array_release(path_bytes);
    if (release_mask & 2) rn_array_release(buffer);
    return result;
}

int rn_write_bytes(const char *path, rn_i64_array *buffer, int64_t length, int release_buffer) {
    const char *operation = "write_bytes";
    if (!path[0]) rn_byte_error(operation, "путь пуст");
    buffer = rn_array_checked(buffer);
    if (length < 0 || (uint64_t)length > buffer->length) rn_byte_error(operation, "длина вне буфера");
    const size_t size = (size_t)length;
    unsigned char *bytes = (unsigned char *)malloc(size ? size : 1);
    if (!bytes) rn_byte_error(operation, "не удалось выделить память");
    for (size_t i = 0; i < size; ++i) {
        const int64_t value = buffer->values[i];
        if (value < 0 || value > 255) { free(bytes); rn_byte_error(operation, "байт вне диапазона 0..255"); }
        bytes[i] = (unsigned char)value;
    }
    FILE *file = rn_open_bytes(path, 1);
    if (!file) { const int cause = errno; free(bytes); rn_byte_io_error(operation, path, cause); }
    const int write_error = fwrite(bytes, 1, size, file) != size ? (errno ? errno : EIO) : 0;
    const int close_failed = fclose(file);
    const int cause = write_error ? write_error : errno;
    free(bytes);
    if (write_error || close_failed) rn_byte_io_error(operation, path, cause);
    if (release_buffer) rn_array_release(buffer);
    return 1;
}

void rn_print_str(const char *value) {
    puts(value != NULL ? value : "null");
}

#ifdef _WIN32

typedef struct { rn_task_fn function; } rn_start_data;

static DWORD WINAPI rn_thread_entry(LPVOID context) {
    rn_start_data *start = (rn_start_data *)context;
    rn_task_fn function = start->function;
    free(start);
    function(NULL);
    return 0;
}

int rn_spawn(rn_task *task, rn_task_fn function) {
    if (task == NULL || function == NULL) {
        errno = EINVAL;
        perror("Ran spawn");
        return -1;
    }
    rn_start_data *start = (rn_start_data *)malloc(sizeof(rn_start_data));
    if (start == NULL) return -1;
    start->function = function;
    task->thread = CreateThread(NULL, 0, rn_thread_entry, start, 0, NULL);
    if (task->thread == NULL) {
        free(start);
        errno = EAGAIN;
        perror("Ran spawn");
        return -1;
    }
    task->started = 1;
    return 0;
}

int rn_await(rn_task *task) {
    if (task == NULL || !task->started) return 0;
    const DWORD result = WaitForSingleObject(task->thread, INFINITE);
    const BOOL closed = CloseHandle(task->thread);
    task->started = 0;
    if (result != WAIT_OBJECT_0 || !closed) {
        errno = EIO;
        perror("Ran await");
        return -1;
    }
    return 0;
}

#else

int rn_spawn(rn_task *task, rn_task_fn function) {
    if (task == NULL || function == NULL) {
        errno = EINVAL;
        perror("Ran spawn");
        return -1;
    }
    const int error = pthread_create(&task->thread, NULL, function, NULL);
    if (error != 0) {
        errno = error;
        perror("Ran spawn");
        return -1;
    }
    task->started = 1;
    return 0;
}

int rn_await(rn_task *task) {
    if (task == NULL || !task->started) return 0;
    const int error = pthread_join(task->thread, NULL);
    if (error != 0) {
        errno = error;
        perror("Ran await");
        return -1;
    }
    task->started = 0;
    return 0;
}

#endif
