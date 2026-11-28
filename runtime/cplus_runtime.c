#include "cplus_runtime.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>

void cp_print_i64(int64_t value) {
    printf("%" PRId64 "\n", value);
}

void cp_print_str(const char *value) {
    puts(value != NULL ? value : "null");
}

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
