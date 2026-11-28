#include "cplus_runtime.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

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
