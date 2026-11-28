#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "cgui.h"
#include "cplus.h"

JNIEXPORT jstring JNICALL
Java_dev_cplus_playground_CguiBridge_nativeVersion(JNIEnv *environment, jclass type) {
    (void)type;
    return (*environment)->NewStringUTF(environment, cgui_version());
}

JNIEXPORT jbyteArray JNICALL
Java_dev_cplus_playground_CguiBridge_nativeRunUtf8(JNIEnv *environment, jclass type, jbyteArray source_bytes) {
    (void)type;
    if (source_bytes == NULL) return NULL;
    const jsize source_length = (*environment)->GetArrayLength(environment, source_bytes);
    char *source = (char *)malloc((size_t)source_length + 1);
    if (source == NULL) return NULL;
    (*environment)->GetByteArrayRegion(environment, source_bytes, 0, source_length, (jbyte *)source);
    if ((*environment)->ExceptionCheck(environment)) {
        free(source);
        return NULL;
    }
    source[source_length] = '\0';
    char *output = cplus_run_source(source);
    free(source);
    if (output == NULL) return NULL;
    const size_t output_length = strlen(output);
    if (output_length > (size_t)INT32_MAX) {
        cplus_free_string(output);
        return NULL;
    }
    jbyteArray result = (*environment)->NewByteArray(environment, (jsize)output_length);
    if (result != NULL) {
        (*environment)->SetByteArrayRegion(environment, result, 0, (jsize)output_length, (const jbyte *)output);
    }
    cplus_free_string(output);
    return result;
}

JNIEXPORT jbyteArray JNICALL
Java_dev_cplus_playground_CguiBridge_nativeListGamesUtf8(JNIEnv *environment, jclass type, jbyteArray source_bytes) {
    (void)type;
    if (source_bytes == NULL) return NULL;
    const jsize source_length = (*environment)->GetArrayLength(environment, source_bytes);
    char *source = (char *)malloc((size_t)source_length + 1);
    if (source == NULL) return NULL;
    (*environment)->GetByteArrayRegion(environment, source_bytes, 0, source_length, (jbyte *)source);
    if ((*environment)->ExceptionCheck(environment)) {
        free(source);
        return NULL;
    }
    source[source_length] = '\0';
    char *menu = cplus_list_games(source);
    free(source);
    if (menu == NULL) return NULL;
    const size_t menu_length = strlen(menu);
    if (menu_length > (size_t)INT32_MAX) {
        cplus_free_string(menu);
        return NULL;
    }
    jbyteArray result = (*environment)->NewByteArray(environment, (jsize)menu_length);
    if (result != NULL) {
        (*environment)->SetByteArrayRegion(environment, result, 0, (jsize)menu_length, (const jbyte *)menu);
    }
    cplus_free_string(menu);
    return result;
}
