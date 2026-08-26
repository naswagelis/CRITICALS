#include <jni.h>
#include <android/log.h>

#define LOG_TAG "SolsticeCrits"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// Упрощенные заглушки под структуры Майнкрафта, чтобы код сразу компилировался
enum class AuthInputAction {
    JUMP_DOWN = 1 << 0,
    JUMPING = 1 << 1,
    WANT_UP = 1 << 2
};

struct Vec3 {
    float x, y, z;
};

// Перехватчик пакета ввода
struct PlayerAuthInputPacket {
    unsigned int mInputData;
    Vec3 mPosDelta;
};

enum class SimpleAnimState {
    START,
    MID_AIR,
    MID_AIR2,
    LANDING,
    FINISHED
};

static SimpleAnimState gAnimState = SimpleAnimState::START;

// Сама логика критов, которая триггерится при отправке пакета движения
extern "C" JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_MainActivity_nativeProcessPacket(JNIEnv *env, jobject thiz, jlong packetPtr) {
    PlayerAuthInputPacket* paip = reinterpret_cast<PlayerAuthInputPacket*>(packetPtr);
    if (!paip) return;

    // Принудительно включаем эмуляцию прыжка для стабильных критов
    paip->mInputData |= static_cast<unsigned int>(AuthInputAction::JUMP_DOWN);
    paip->mInputData |= static_cast<unsigned int>(AuthInputAction::JUMPING);
    paip->mInputData |= static_cast<unsigned int>(AuthInputAction::WANT_UP);

    switch (gAnimState) {
        case SimpleAnimState::START:
            paip->mPosDelta.y = -0.07840000092983246f;
            gAnimState = SimpleAnimState::MID_AIR;
            break;

        case SimpleAnimState::MID_AIR:
            paip->mPosDelta.y += -0.07840000092983246f;
            gAnimState = SimpleAnimState::MID_AIR2;
            break;

        case SimpleAnimState::MID_AIR2:
            paip->mInputData &= ~static_cast<unsigned int>(AuthInputAction::JUMP_DOWN);
            paip->mInputData &= ~static_cast<unsigned int>(AuthInputAction::JUMPING);
            paip->mInputData &= ~static_cast<unsigned int>(AuthInputAction::WANT_UP);

            paip->mPosDelta.y += -0.1552319973707199f;
            gAnimState = SimpleAnimState::LANDING;
            break;

        case SimpleAnimState::LANDING:
            paip->mPosDelta.y = -0.07840000092983246f;
            gAnimState = SimpleAnimState::FINISHED;
            break;

        case SimpleAnimState::FINISHED:
            gAnimState = SimpleAnimState::START;
            break;
    }
}

// Точка входа Android при загрузке библиотеки
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    LOGI("Criticals .so loaded successfully!");
    return JNI_VERSION_1_6;
}
