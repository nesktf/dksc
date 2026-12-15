## dksc
dksc is an experimental deko3d shader compiler.

deko3d doesn't ship with a compiler, so this library tries to fill that gap
and provide a way for Nintendo Switch homebrew to generate dksh shaders at runtime.

### API
The library API tries to mimic the deko3d API. We provide a primary C API and a complementary
C++ API with RAII wrappers.

Shader compilation is separated in different compiler "sessions", you can allocate multiple
compiler objects and even use them across multiple threads.

```c
  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);

  DkscCompiler compiler;
  dkscCompilerCreate(&maker, &compiler);

  DkscCompileRequest request;
  dkscCompileRequestDefaults(&request);
  request.stage = DkscStage_Vertex;
  request.source = shader_source;
  request.sourceSize = strlen(shader_source);

  DkscShader shader;
  DkscDiagnostics diagnostics;
  dkscCompile(compiler, &request, &shader, &diagnostics);
```

The library also has some basic reflection capabilities. See the
[example homebrew](./example/main.cpp) for more usage details. 

## Using the image with deko3d

The shader owns a DKSH image. The control section starts at the
image address and the code section is returned by `dkscShaderGetDkshCode`.

```c
size_t controlSize, codeSize;
const void* control = dkscShaderGetDkshControl(shader, &controlSize);
const void* code = dkscShaderGetDkshCode(shader, &codeSize);

/* copy `code` into a DkMemBlock created with DkMemBlockFlags_Code at a
 * 256 byte aligned codeOffset */

DkShaderMaker maker;
dkShaderMakerDefaults(&maker, codeMem, codeOffset);
maker.control = control;
dkShaderInitialize(&shaderObj, &maker);
```

The library does not allocate or upload GPU memory. The control data must stay
alive at least until `dkShaderInitialize` reads it and the code must live in the
device's code memory for as long as the shader is used.

## Building
Supported builds are Linux, MinGW/Windows and devkitA64 for Nintendo Switch homebrew.

Requirements:
- CMake >= 3.20
- A C++20 compiler
- A C99 compiler

Linux, static library:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDKSC_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure # for running tests
```

Nintendo Switch (devkitPro):

```sh
cmake -S . -B build-switch -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/Switch.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-switch

```

MinGW-w64: configure CMake with a toolchain file or with
`CMAKE_C_COMPILER`/`CMAKE_CXX_COMPILER` pointing at the MinGW compilers.

For usage in your applications, you can either just add the project with `add_library` in cmake 
or use `find_package` (if you installed the library in your system):

```cmake
find_package(dksc CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE dksc::dksc)
```

## Credits
The library is derived from [UAM by fincs](https://github.com/devkitPro/uam/),
which uses Mesa and nouveau sources. UAM's license and the Mesa license are
appended at the end of this project's license.

The changes below are some of the modifications applied to Mesa and UAM:

- `uam/glsl_frontend.*`
  - Replaced the single global `gl_context` with opaque per session contexts.
  - Replaced process global type/builtin teardown in compiler destruction with
    persistent Mesa caches protected by non stubbed locks.
  - Added a diagnostics callback and removed direct `stderr`.
  - Added allocation checks and retained compile/link warnings in diagnostics.
  - Added a post link hook between the final linked GLSL passes and TGSI
    translation (to copy source level refelction data).
- `uam/compiler_iface.*`
  - The compiler backend now receives a session context and a diagnostics sink.
  - Replaced file output methods with a memory DKSH image builder.
  - Frees backend owned code, symbol, relocation, and fixup buffers.
  - Frees linked shader programs, their parameter lists, and the uniform hash
    table.
  - Exposed internal accessors for the linked GLSL program, backend program
    information and the generated DKSH program header.
- `mesa-imported/compiler/glsl_types.cpp`: copies cached type pointers before releasing the
  hashtable mutex, fixing a use after unlock race during cache rehashing.
- `mesa-imported/glsl/builtin_functions.cpp` and Mesa caches: now back their C11 mutexes with
  real pthread or Windows SRW locks.
- `mesa-imported/state_tracker/st_glsl_to_tgsi.cpp`: moved a mutable function local static
  array recursion counter into the per program visitor.
- `mesa-importedtgsi/tgsi_info.c`: removed an unsynchronized first call validation write.
- `mesa-importedutil/u_debug.c`: removed an unsynchronized lazily initialized debug option
  cache that is always disabled by this standalone compiler.
- `codegen/nv50_ir.cpp`: initialized the per instruction scheduling word.
- `mesa-imported/c11/threads.h`: implemented the mutex subset needed by the compiler using
  pthreads or Windows SRW locks instead of the noop stubs.
- `mesa-imported/glsl/glsl_parser.cpp`, `glsl_lexer.cpp`, `glcpp-parse.c`,
  `glcpp-lex.c`, and `ir_expression_operation*.h` are generated artifacts
  added in for a reproducible build without parser generators.
