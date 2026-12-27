package com.cylinderbank.sandbox;

import android.content.Context;
import android.util.Log;
import android.view.SurfaceHolder;
import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

public class SandboxActivity extends SDLActivity {
    private static native void nativeSurfaceReady();
    private static native void nativeSurfaceClosing();

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new SandboxSurface(context);
    }

    private static class SandboxSurface extends SDLSurface {
        SandboxSurface(Context context) {
            super(context);
        }

        @Override
        public void surfaceChanged(SurfaceHolder holder,
                                   int format,
                                   int width,
                                   int height) {
            if (width <= 0 || height <= 0) {
                nativeSurfaceClosing();
            }

            super.surfaceChanged(holder, format, width, height);

            if (mIsSurfaceReady && width > 0 && height > 0) {
                nativeSurfaceReady();
                Log.i("CylinderBank", "Native surface ready");
            } else {
                nativeSurfaceClosing();
            }
        }

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            Log.i("CylinderBank", "Native surface closing");

            nativeSurfaceClosing();

            Log.i("CylinderBank", "Renderer released surface");

            super.surfaceDestroyed(holder);
        }
    }
}