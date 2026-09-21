#include "log.h"

#include <mpv/client.h>

#include "globals.h"

static constexpr char MPV_UNAVAILABLE_MESSAGE[] =
    "libmpv is not initialized or is shutting down";

static bool is_mpv_initialized()
{
    return g_mpv != NULL && !g_shutdown_requested;
}

void throw_java_exception(JNIEnv *env, const char *msg)
{
    ALOGE("%s", msg);
    if (!env || env->ExceptionCheck())
        return;

    jclass exception_class = env->FindClass("java/lang/IllegalStateException");
    if (!exception_class)
        return;
    env->ThrowNew(exception_class, msg);
    env->DeleteLocalRef(exception_class);
}

bool check_mpv_initialized()
{
    if (__builtin_expect(is_mpv_initialized(), 1))
        return true;
    ALOGE("%s", MPV_UNAVAILABLE_MESSAGE);
    return false;
}

bool require_mpv_initialized(JNIEnv *env)
{
    if (__builtin_expect(is_mpv_initialized(), 1))
        return true;
    throw_java_exception(env, MPV_UNAVAILABLE_MESSAGE);
    return false;
}
