#include "AndroidSurface.hpp"

#include <exception>
#include <jni.h>

cb::sandbox::SurfaceGate &cb::sandbox::android_surface_gate()
{
    static SurfaceGate gate;

    return gate;
}

extern "C" JNIEXPORT void JNICALL
Java_com_cylinderbank_sandbox_SandboxActivity_nativeSurfaceReady(JNIEnv *, jclass)
{
    try
    {
        cb::sandbox::android_surface_gate().open();
    }
    catch(...)
    {
        std::terminate();
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_cylinderbank_sandbox_SandboxActivity_nativeSurfaceClosing(JNIEnv *, jclass)
{
    try
    {
        cb::sandbox::android_surface_gate().close_and_wait();
    }
    catch(...)
    {
        std::terminate();
    }
}