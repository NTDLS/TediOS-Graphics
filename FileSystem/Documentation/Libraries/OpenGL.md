# OpenGL

OpenGL ES 3.1 and EGL 1.5, from Mesa 26.3.3, drawn on the processor by its renderer `softpipe`. The functions are those of the standard: see the
[reference pages of Khronos](https://registry.khronos.org/).

## Using it

In the `Build.bat` of an application: `OpenGL LibStdCxx Newlib`. The headers are `<EGL/egl.h>`, `<GLES2/gl2.h>` and `<GLES3/gl31.h>`.

There are no forms in EGL here. An application draws into a buffer (a "pbuffer"), reads the pixels with `glReadPixels()` and shows them itself:

1. `eglGetDisplay(EGL_DEFAULT_DISPLAY)` and `eglInitialize()`.
2. `eglChooseConfig()` with `EGL_SURFACE_TYPE, EGL_PBUFFER_BIT`.
3. `eglCreatePbufferSurface()`, `eglCreateContext()` and `eglMakeCurrent()`.
4. Draw, then `glReadPixels()`. The first line is the bottom one, and each pixel is red, green, blue and alpha. An `Image` of TightOS wants the top line
   first and `0xAARRGGBB`.

`Source/Apps/GlesTest/Source/Cube.cpp` does all of this.

## What is not there

- `eglCreateWindowSurface()`: there is nothing to give it.
- Desktop OpenGL and OpenGL ES 1.
- The graphics card: nothing uses it.
- Loading other drivers, and a cache of shaders on the disk.
