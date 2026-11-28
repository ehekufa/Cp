#include "cplus_runtime.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

void cp_print_bool(int value) {
    puts(value ? "true" : "false");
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
