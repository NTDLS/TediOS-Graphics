Mesa 26.3.3 for TightOS: OpenGL ES 3.1 and EGL, drawn on the processor by softpipe. The library is Source/Common/OpenGL.
License: MIT, mostly. See Original/license.rst.

From https://archive.mesa3d.org, mesa-26.3.3.tar.xz.

What is where:
  Original       The files of Mesa that are compiled or included, with the changes of TightOS.patch.
  Generated      What meson and the scripts of Mesa have made.
  Public         The headers that applications include: EGL, GLES2, GLES3 and KHR.
  Config         For meson, only for another version.

TightOS.patch has all changes, also those to meson.build: "patch -p1 < TightOS.patch" in the directory of Mesa.
  meson.build, detect_os.h, u_endian.h, eglplatform.h    What TightOS is.
  meson.build                                            EGL draws into pictures, without the DRM of a kernel.
  loader, u_dl.c, egl_dri2.c                             No loading of libraries: the driver is linked in.
  log.c                                                  No system log.
  u_thread.c                                             No clock for the time of one thread.
  c99_alloca.h, drm.h, os_misc.c                         Headers.

Gaps of TightOS that the patch goes around: dlopen(), syslog() and pthread_getcpuclockid().

To update:
1. The tools, on the PC: Python 3.11 with mako, PyYAML and packaging; meson and ninja; MSYS2 with flex and bison; the compiler of TightOS in
   C:\tOSBuildTools, see Config\cross.ini.
2. Unpack the new version of Mesa, apply TightOS.patch, then: Config\configure.bat <Mesa> <build directory> <directory with meson and ninja>
3. python -I Config\import.py <Mesa> <build directory>
