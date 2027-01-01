# CMake, CTest and GitHub Actions

Notes on [Learning CMake, part 1](https://www.youtube.com/watch?v=lZ4VytXLNSo), in the video's order. The code is a small project that does the same things as the video's. The Linux commands were run. The Windows ones are explained but weren't.

In one sentence: **you describe what you want built, and CMake writes the build instructions for whatever computer you're on.**

Think of a recipe and a kitchen. `CMakeLists.txt` is the recipe. CMake looks at the kitchen it's in and writes detailed steps for the tools there. It doesn't compile anything itself.

## Run it

From this folder:

```
cmake -S . -B build && cmake --build build
cd build && ./hello && ./hello -v && ctest
```

## 0:00 Why CMake?

The author is writing a C++ game in Visual Studio with two outside libraries: SFML for graphics and sound, and JsonCpp for reading JSON. They want to build the game on other systems, and to add more libraries without pain.

Visual Studio's project files (`.sln` is a group of projects, `.vcxproj` is one project) are made for Visual Studio. CMake lets you write one recipe and creates those files, or Makefiles, from it.

## 1:36 The first project

Visual Studio has an optional CMake add-on. The author skips its template and starts with an empty folder, a `main.cpp` that prints a greeting, and a `CMakeLists.txt`. That name must be spelled exactly, capitals included, because CMake looks for it.

```cmake
cmake_minimum_required(VERSION 3.16)
```

"You need at least this version of CMake." Older ones stop with a clear error.

```cmake
project(hello VERSION 1.0)
```

Names the project and gives it a version. CMake stores these in variables such as `PROJECT_VERSION`, which are used later.

```cmake
add_executable(hello main.cpp)
```

"Make a program called `hello` from `main.cpp`." CMake calls `hello` a **target**, meaning a thing to build. More source files would go after `main.cpp`.

```cmake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
```

`set` stores a value in a variable. `CXX` means C++. The first line asks for C++17. The second says "fail if the compiler can't do it", because otherwise CMake quietly uses an older version.

Visual Studio puts its generated files in a folder called `out`.

## 5:08 The command line

`cmake --version` checks that CMake is installed. `cmake --help` ends with a list of **generators**: the kinds of build files CMake can write, with `*` beside the default.

Step 1, configure:

```
cmake -S . -B build
```

- `-S` is the **source** folder, where `CMakeLists.txt` is. `.` means "here".
- `-B` is the **build** folder, where generated files go.

The author goes into the build folder first, so they use `-S ../..` and `-B .` instead. Nothing is compiled yet.

Step 2, build:

```
cmake --build build
```

This starts the real compiler and linker. You don't need to know if Make or Visual Studio is underneath.

**Debug and Release.** Debug keeps extra information for a debugger. Release is optimised and smaller. `hello` was 71 KB in Debug and 17 KB in Release.

| Tool | When you choose | How |
|---|---|---|
| Visual Studio | step 2 | `cmake --build . --config Release` |
| Makefiles | step 1 | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` |

`-D` means "set this variable from the command line".

**Win32.** `cmake -A Win32 ...` makes a 32-bit Windows program. `-A` is for **architecture**, the kind of processor to build for.

**MinGW.** This is the GCC compiler for Windows. `cmake -G "MinGW Makefiles" ...` picks that generator, so the same recipe is now built by `g++` instead of Microsoft's compiler. The recipe didn't change, only the kitchen did.

Each version gets its own folder (`win64`, `win32`, `mingw`), because a build folder remembers its settings and they shouldn't mix.

## 8:15 Git and .gitignore

Git should store the recipe, not the cooked food. The video ignores three folders:

- `.vs/`: Visual Studio's personal settings
- `out/`: Visual Studio's build files
- `build/`: command-line build files

Anyone can recreate all three. Without Visual Studio you only need `build/`.

## 9:21 Copying data files

Games need images and sounds beside the program. The example uses a text file, `resources/greeting.txt`, which the program opens with `std::ifstream` and reads with `std::getline`.

At first it fails. `resources/greeting.txt` is a **relative path**, so it's looked up from the folder you run in, and the file isn't there. The fix:

```cmake
add_custom_command(TARGET hello POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources
        $<TARGET_FILE_DIR:hello>/resources)
```

- `add_custom_command`: run an extra command.
- `TARGET hello POST_BUILD`: run it right after `hello` is built. So it must come after `add_executable`.
- `${CMAKE_COMMAND}`: the path of CMake itself. `${...}` reads a variable.
- `-E copy_directory`: CMake's own copy tool. `cp` doesn't exist everywhere, and this does.
- `${CMAKE_SOURCE_DIR}/resources`: copy from here.
- `$<TARGET_FILE_DIR:hello>/resources`: copy to here, the folder the program ends up in.

`$<...>` is a **generator expression**: a blank filled in late, when the plan is written. CMake needs that because the folder can differ, for example `Debug/` or `Release/`.

## 11:29 Version and build time

The goal is that `./hello -v` prints the version. The template is `configure/about.txt`:

```
Version @PROJECT_VERSION@
Configured at @BUILD_TIME@
```

Then, in `CMakeLists.txt`:

```cmake
string(TIMESTAMP BUILD_TIME "%Y-%m-%d %H:%M:%S")
configure_file(configure/about.txt resources/about.txt @ONLY)
```

- `string(TIMESTAMP ...)` stores the current time in `BUILD_TIME`.
- `configure_file` copies the template into the build folder and replaces each `@NAME@` with its value.
- `@ONLY` leaves any `${...}` text alone.

CMake's own tutorial does this with a C++ header. The author prefers a text file that the program reads.

In `main`, `argc` is how many words were typed and `argv` holds them. So `strcmp(argv[1], "-v") == 0` means "the first argument is `-v`". `strcmp` returns 0 when two strings are equal.

**The time gets stuck.** It's set in step 1, and building again normally runs only step 2. Editing `CMakeLists.txt`, such as changing the version, makes step 1 run again. In Visual Studio you can also choose "Generate Cache".

**The fix from Stack Overflow.** Put the timestamp in a separate CMake script, and make the program depend on a custom target that runs it. Custom targets run on **every** build. The author decides it isn't worth it, since a real release starts from a clean build anyway.

## 14:38 Tests with CTest

```cmake
enable_testing()
add_test(NAME greeting COMMAND hello)
set_tests_properties(greeting PROPERTIES
    PASS_REGULAR_EXPRESSION "Hello from a resource file")
```

- `enable_testing()` turns testing on.
- `add_test` gives the test a name and a command to run.
- `PASS_REGULAR_EXPRESSION` passes the test if the pattern appears anywhere in the output, and then the exit code is ignored. Without it, exit code 0 means pass.

The second test runs `hello -v` and looks for the version:

```cmake
"Version ${PROJECT_VERSION_MAJOR}\\.${PROJECT_VERSION_MINOR}"
```

For version 1.0, major is 1 and minor is 0, so the test keeps working when you change the version. `\\.` means a real dot, because a plain `.` in a pattern matches any character.

Run these inside the build folder:

- `ctest` runs every test.
- `ctest -N` lists them without running.
- `ctest -VV` shows everything they print.

The author's older tests are functions that return true, all in one program. CTest runs commands, so they must either make one program per test or one program that takes a test name.

## 16:45 GitHub Actions

GitHub can build and test your code on its own machine each time you push. You describe that in a file under `.github/workflows/`. This repository's is [build.yml](../.github/workflows/build.yml), and it does the same configure, build and test you do by hand.

- `on: [push]`: when to run.
- `runs-on: ubuntu-latest`: a fresh Linux machine.
- `uses: actions/checkout@v4`: download your code.
- each `run:` line: a command to run.

The author had to fix the folder paths, because their project isn't at the top of the repository. Then `strcmp` failed to compile. They had forgotten `#include <cstring>`. Visual Studio happened to accept that and Linux didn't. Catching this is why you build on more than one system.

Last, they add a **status badge** to the README, a small picture that says if the latest run passed.

## 18:37 What's next

Part 2 covers splitting code into folders, building static libraries and managing outside libraries.

## The whole video in five lines

1. `CMakeLists.txt` says what to build.
2. `cmake -S . -B build` writes the plan.
3. `cmake --build build` follows it.
4. `ctest` checks the result.
5. GitHub Actions repeats 2 to 4 on a clean machine.

## Check yourself

Change the text in `resources/greeting.txt`, run only `cmake --build build`, and run `./hello` again from `build`. It still prints the **old** text. Why? Hint: look at when `POST_BUILD` runs.
