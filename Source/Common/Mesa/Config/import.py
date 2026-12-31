"""Takes over what a build of Mesa with meson has made, for another version of Mesa. See ..\\README.txt.

    python -I import.py <the source tree of Mesa that meson used> <the directory of its build>

The build has to be configured with cross.ini and be complete up to the linking of libgallium. This writes, next to this directory:
    Original    The files of Mesa that are compiled or included, from the source tree.
    Generated   What the build has made.
    Public      The headers that applications include.
and Library.txt of ..\\..\\OpenGL.
"""
import collections
import json
import os
import re
import shlex
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MESA = os.path.dirname(HERE)
COMMON = os.path.dirname(MESA)
LIBRARY = os.path.join(COMMON, 'OpenGL')

# What of meson goes into the library: the static libraries of libgallium, and what meson links as libEGL and libGLESv2.
TARGETS = ('libmesa_util_c11', 'libglcpp', 'libglsl', 'libcompiler', 'libnir', 'libvtn', 'libpipe_loader_static', 'libgallium.a', 'libgalliumvl.a',
    'libsoftpipe', 'libdri', 'libswdri', 'libws_null', 'libwsw', 'libloader', 'libglapi.a', 'libmesa.a', 'libmesa_sse41', 'libblake3',
    'libmesa_util.a', 'libmesa_util_clflush.a', 'libmesa_util_clflushopt', 'libmesa_util_simd', 'libxmlconfig', 'libgallium-26.3.3.so',
    'libEGL.so', 'libGLESv2.so')

# Options of each file that matter. The others are warnings, or the same for all.
KEPT = re.compile(r'^(-D|-std=|-m(?!64$)|-f(no-math-errno|no-trapping-math|no-strict-aliasing))')


def norm(path):
    return os.path.normcase(os.path.abspath(path))


def below(path, directory):
    return norm(path).startswith(norm(directory) + os.sep)


def copy(source, target):
    os.makedirs(os.path.dirname(target), exist_ok=True)
    shutil.copyfile(source, target)


def main(source, build):
    source = os.path.abspath(source)
    build = os.path.abspath(build)

    def place(path):
        """Where a file of the source tree or of the build goes, None if it is neither."""
        if below(path, build):
            return os.path.join(MESA, 'Generated', os.path.relpath(path, build))
        if below(path, source) or norm(path) == norm(source):
            return os.path.normpath(os.path.join(MESA, 'Original', os.path.relpath(path, source)))
        if norm(path) == norm(build):
            return os.path.join(MESA, 'Generated')
        return None

    with open(os.path.join(build, 'compile_commands.json')) as file:
        commands = json.load(file)

    sources = []
    objects = set()
    for entry in commands:
        output = entry['output'].replace('\\', '/')
        target = output.rsplit('/', 1)[0].rsplit('/', 1)[-1][:-2]
        if not any(target == name or target == name + '.a' or (target.startswith(name + '.')) for name in TARGETS):
            continue
        arguments = [argument[1:-1] if argument.startswith('"') else argument for argument in re.findall(r'"(?:\\.|[^"\\])*"|\S+', entry['command'])]
        path = os.path.abspath(os.path.join(entry['directory'], entry['file']))
        options = []
        includes = []
        for index, argument in enumerate(arguments):
            if argument.startswith('-I'):
                includes.append(os.path.abspath(os.path.join(entry['directory'], argument[2:])))
            elif KEPT.match(argument):
                options.append(argument)
        sources.append((path, options, includes))
        objects.add(output)

    # The files that the compiler has read, as ninja has them.
    wanted = set()
    text = subprocess.run(['ninja', '-C', build, '-t', 'deps'], capture_output=True, text=True, check=True).stdout
    used = False
    for line in text.splitlines():
        if line and not line.startswith(' '):
            used = line.split(': ', 1)[0].replace('\\', '/') in objects
        elif used and line.strip():
            path = os.path.abspath(os.path.join(build, line.strip()))
            if os.path.isfile(path) and place(path):
                wanted.add(path)
    for path, _, _ in sources:
        wanted.add(path)

    for name in ('Original', 'Generated', 'Public'):
        shutil.rmtree(os.path.join(MESA, name), ignore_errors=True)
    for path in wanted:
        copy(path, place(path))
    # The flex of MSYS2 says that C++ is C of 1999, which the headers of TightOS then believe.
    lexer = os.path.join(MESA, 'Generated', 'src', 'compiler', 'glsl', 'glsl_lexer.cpp')
    with open(lexer, 'rb') as file:
        text = file.read()
    with open(lexer, 'wb') as file:
        file.write(re.sub(rb'#define __STDC_VERSION__ 199901\r?\n', b'', text))
    for directory in ('EGL', 'GLES2', 'GLES3', 'KHR'):
        for name in os.listdir(os.path.join(source, 'include', directory)):
            if name.endswith('.h'):
                copy(os.path.join(source, 'include', directory, name), os.path.join(MESA, 'Public', directory, name))
    copy(os.path.join(source, 'docs', 'license.rst'), os.path.join(MESA, 'Original', 'license.rst'))

    def relative(path):
        return os.path.relpath(path, LIBRARY)

    # Definitions of all files are options of the library, the others are given for the files that have them.
    common = [option for option in sources[0][1] if all(option in options for _, options, _ in sources)]
    directories = []
    for _, _, includes in sources:
        for include in includes:
            placed = place(include)
            if placed and os.path.isdir(placed) and placed not in directories:
                directories.append(placed)

    lines = ['# Mesa: OpenGL ES and EGL, drawn on the processor. Made by ..\\Mesa\\Config\\import.py, see ..\\Mesa\\README.txt.',
        'separate', 'archive', 'uses LibStdCxx', 'uses Newlib', '']
    lines += ['option ' + option for option in ('-w', '-ffunction-sections', '-fdata-sections', '-fno-exceptions', '-Wa,-mrelax-relocations=no')]
    lines += ['cpp-option -fno-rtti', '']
    lines += ['include ' + relative(directory) for directory in directories]
    lines += ['user-include ..\\Mesa\\Public', '']
    lines += ['option ' + option for option in common]
    lines.append('')
    for path, options, _ in sorted(sources, key=lambda item: norm(item[0])):
        more = ''.join(' ' + option for option in options if option not in common)
        lines.append('source %s%s' % (relative(place(path)), more))

    os.makedirs(LIBRARY, exist_ok=True)
    with open(os.path.join(LIBRARY, 'Library.txt'), 'w', newline='\r\n') as file:
        file.write('\n'.join(lines) + '\n')
    print('%d files, %d sources, %d include directories' % (len(wanted), len(sources), len(directories)))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
