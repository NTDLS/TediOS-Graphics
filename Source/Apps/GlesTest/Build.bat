@ECHO OFF
REM Checks OpenGL ES. Mesa takes a while the first time.
CALL "%~dp0..\..\Common\BuildApplication.bat" "%~dp0" GlesTest OpenGL LibStdCxx Newlib %*
