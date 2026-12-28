# TediOS-Graphics

OpenGL ES and EGL for [TediOS](https://github.com/NTDLS/TediOS-System), from Mesa. Everything is drawn on the processor.

| Directory | What is in it |
|---|---|
| `Source/Common/Mesa` | The files of Mesa, see its README.txt. |
| `Source/Common/OpenGL` | The library that applications name. |
| `Source/Apps/GlesTest` | Checks what OpenGL ES draws. |
| `Source/Apps/GlesDemo` | A turning cube in a form. |

`Build.bat` here builds the applications. `BuildEverything.bat` of TediOS-System, which has to be next to this repository, puts them on the images.
How to use the library: [FileSystem/Documentation/Libraries/OpenGL.md](FileSystem/Documentation/Libraries/OpenGL.md).
