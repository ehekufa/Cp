#include <jni.h>
#include "cgui.h"

JNIEXPORT jstring JNICALL
Java_dev_cplus_playground_CguiBridge_nativeVersion(JNIEnv *environment, jclass type) {
    (void)type;
    return (*environment)->NewStringUTF(environment, cgui_version());
}
