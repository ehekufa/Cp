#ifndef CPLUS_RUNTIME_H
#define CPLUS_RUNTIME_H

#include <stdint.h>
#include <stddef.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void *(*cp_task_fn)(void *);
typedef struct {
    pthread_t thread;
    int started;
} cp_task;

void cp_print_i64(int64_t value);
void cp_print_str(const char *value);
int cp_spawn(cp_task *task, cp_task_fn function);
int cp_await(cp_task *task);

#ifdef __cplusplus
}
#endif

#endif
