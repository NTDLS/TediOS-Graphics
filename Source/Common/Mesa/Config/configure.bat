@ECHO OFF
REM Configures and builds Mesa with meson on the PC, for import.py. Only for another version of Mesa: the build of TightOS does not use this.
REM   configure.bat <the source tree of Mesa> <the directory for the build> <the directory with meson and ninja, as unpacked from their wheels>
SETLOCAL
IF NOT DEFINED TOOLS SET TOOLS=C:\tOSBuildTools
SET PYTHONPATH=%~3
SET PATH=%~3\ninja-1.13.2.data\scripts;%TOOLS%\python311;%TOOLS%\msys64\usr\bin;%PATH%
python -m mesonbuild.mesonmain setup "%~2" "%~1" --cross-file "%~dp0cross.ini" --buildtype=release --default-library=static --wrap-mode=nodownload ^
	-Dgallium-drivers=softpipe -Dvulkan-drivers= -Dplatforms= -Degl=enabled -Degl-native-platform=surfaceless -Dopengl=false -Dgles1=disabled ^
	-Dgles2=enabled -Dglx=disabled -Dgbm=disabled -Dllvm=disabled -Dshader-cache=disabled -Dxmlconfig=disabled -Dexpat=disabled -Dzstd=disabled ^
	-Dzlib=disabled -Dlmsensors=disabled -Dvideo-codecs= -Dbuild-tests=false || EXIT /B 1
REM The compiler does not know -pthread: the threads of TightOS are in Newlib.
python -c "import re,sys; p=sys.argv[1]; t=open(p).read(); open(p,'w').write(re.sub(r'\s\x22?-pthread\b\x22?', '', t))" "%~2\build.ninja"
REM The first time, the file that flex makes does not compile: it says that C++ is C of 1999.
ninja -C "%~2" -k 0 >NUL
python -c "import sys; p=sys.argv[1]; t=open(p,'rb').read(); open(p,'wb').write(t.replace(b'#define __STDC_VERSION__ 199901', b''))" "%~2\src\compiler\glsl\glsl_lexer.cpp"
REM The one thing that fails now is the linking of the shared libraries, which TightOS does not use.
ninja -C "%~2" -k 0
