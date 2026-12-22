#include <list>
#include <vector>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <string>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "dobby.h"

void (*DrawCards)();
void (*PassTurn)();
void *menuInstance = nullptr;
bool triggerChangeGame = false;
void (*OnChangeGameClicked)(void *instance);
void (*old_Start)(void *instance);

void new_Start(void *instance) {
    if (instance != nullptr) {
        menuInstance = instance;
        LOGI(OBFUSCATE("menuInstance captured: %p"), instance);
    }
    if (old_Start != nullptr) old_Start(instance);
}

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;
    const char *features[] = {
        OBFUSCATE("Button_سحب كرت الآن"),
        OBFUSCATE("Button_تخطي الدور"),
        OBFUSCATE("Button_الانتقال للعبة أخرى"),
    };
    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)env->NewObjectArray(Total_Feature,
        env->FindClass(OBFUSCATE("java/lang/String")), env->NewStringUTF(""));
    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));
    return (ret);
}

#define targetLibName OBFUSCATE("libil2cpp.so")

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName,
             jint value, jlong Lvalue, jboolean boolean, jstring str) {
    switch (featNum) {
        case 0: if (DrawCards != nullptr) { DrawCards(); LOGI("DrawCards"); } break;
        case 1: if (PassTurn  != nullptr) { PassTurn();  LOGI("PassTurn");  } break;
        case 2:
            if (menuInstance != nullptr && OnChangeGameClicked != nullptr) {
                OnChangeGameClicked(menuInstance);
                LOGI("OnChangeGameClicked");
            } else {
                LOGE("menuInstance NULL");
            }
            break;
    }
}

void *hack_thread(void *) {
    while (!isLibraryLoaded(targetLibName)) sleep(1);
    DrawCards = (void (*)()) getAbsoluteAddress(targetLibName, OBFUSCATE("0x4FF548C"));
    PassTurn  = (void (*)()) getAbsoluteAddress(targetLibName, OBFUSCATE("0x5339E90"));
    OnChangeGameClicked = (void (*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x4B3DF78"));
    HOOK_LIB(targetLibName, OBFUSCATE("0x4B3DCBC"), new_Start, old_Start);
    LOGI(OBFUSCATE("Done"));
    return nullptr;
}

__attribute__((constructor))
void lib_main() { std::thread(hack_thread).detach(); }
