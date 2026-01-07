
#include <jni.h>
#include <android/log.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"VORTEX",__VA_ARGS__)

extern "C"
JNIEXPORT void JNICALL
Java_com_vortex_final3678_MainActivity_nativeInit(JNIEnv*, jclass) {
 LOGI("Native platform initialized");
}
