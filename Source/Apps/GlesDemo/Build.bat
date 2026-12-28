@ECHO OFF
REM Shows a turning cube that OpenGL ES draws, in a form.
CALL "%~dp0..\..\Common\BuildApplication.bat" "%~dp0" GlesDemo OpenGL Forms Imaging LibStdCxx Newlib %*
