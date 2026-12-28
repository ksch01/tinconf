# tinconf

**A tiny binary data persistence library for C.**

![CI](https://github.com/ksch01/tinconf/actions/workflows/ci.yml/badge.svg?branch=main&event=push)

tinconf is a lightweight C library for saving and loading arbitrary binary data. It can be used to persist anything from raw byte buffers and binary blobs to C structs and application configuration.

No serialization, no complex file formats, no external dependencies. Just two simple functions.

## Features

- Simple API with `tcRead()` and `tcWrite()`
- Reads and writes arbitrary binary data
- Suitable for byte buffers, binary blobs, C structs and configuration data
- Lightweight and dependency-free
- Cross-platform: Windows, Linux, macOS and BSD
- Header-only library
- Atomic file replacement when writing
- C99 compatible

## Platform compatibility

| Platform | Implementation |
|---|---|
| Windows | Win32 API |
| Linux | POSIX |
| macOS | POSIX |
| FreeBSD | POSIX |
| OpenBSD | POSIX |
| NetBSD | POSIX |

## Getting started

### Manual Installation

Copy `include/tinconf.h` into your project and include it:

```c
#include "tinconf.h"
```

Define `TINCONF_IMPLEMENTATION` in exactly one C source file before including the header:

```c
#define TINCONF_IMPLEMENTATION
#include "tinconf.h"
```

All other source files only need to include the header normally.

### CMake

`tinconf` supports installation through CMake and can be used with `find_package()`.

To install `tinconf`:

```bash
git clone https://github.com/ksch01/tinconf.git
cd tinconf

cmake -S . -B build
cmake --install build --prefix /usr/local
```

To use `tinconf` in your CMake project:

```cmake
find_package(tinconf CONFIG REQUIRED)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE tinconf::tinconf)
```

Then include `tinconf.h` as described in the [Manual Installation](#manual-installation) section above.

### Usage

`tinconf` can persist any binary data by specifying a pointer to the data and its size.

#### Saving and loading a binary buffer

```c
#include "tinconf.h"

unsigned char data[] = {
    0xDE, 0xAD, 0xBE, 0xEF
};

/* Save binary data */
TcResult result = tcWrite("data.bin", data, sizeof(data));

if (result < TC_OK) {
    // Handle error.
}

/* Load binary data */
unsigned char buffer[sizeof(data)];

result = tcRead("data.bin", buffer, sizeof(buffer));

if (result < TC_OK) {
    // Handle error.
}
```

#### Persisting C structs

A common use case is persisting C structs, for example application configuration:

```c
#include "tinconf.h"

typedef struct {
    int width;
    int height;
    float volume;
    int fullscreen;
} AppConfig;
```

Save the configuration:

```c
AppConfig config = {
    .width = 1920,
    .height = 1080,
    .volume = 0.8f,
    .fullscreen = 1
};

TcResult result = tcWrite("config.bin", &config, sizeof(config));

if (result < TC_OK) {
    // Handle error.
}
```

Load the configuration:

```c
AppConfig config;

TcResult result = tcRead("config.bin", &config, sizeof(config));

if (result == TC_OK_NO_FILE) {
    // No configuration file exists yet.
} else if (result < TC_OK) {
    // Handle read error.
}
```

## API reference

### `tcWrite`

```c
TcResult tcWrite(const char* filename, const void* data, size_t size);
```

Writes `size` bytes from `data` to `filename`.

The data is first written to a temporary file and then moved to the destination.

### `tcRead`

```c
TcResult tcRead(const char* filename, void* data, size_t size);
```

Reads exactly `size` bytes from `filename` into `data`.

If the file does not exist, `TC_OK_NO_FILE` is returned.

### Result codes

| Result | Description |
|---|---|
| `TC_ERR_NO_DEL` | Operation failed and a temporary file could not be removed. |
| `TC_ERR_NO_FIT` | Operation failed because the file did not supply the exact expected amount of bytes. |
| `TC_ERR` | Operation failed. |
| `TC_OK` | Operation completed successfully. |
| `TC_OK_NO_FILE` | No file was found. |

Check whether an operation succeeded using:

```c
if (result < TC_OK) {
    // Error handling
}
```

## Important notes

`tinconf` stores raw binary data without serialization, conversion or interpretation.

This means:

- The library does not interpret or modify the data being stored.
- The caller is responsible for providing valid buffers and the correct data size.
- When persisting structs, their layout must be compatible when saving and loading.
- Compiler, architecture, alignment and padding differences can affect compatibility.
- Changing a struct definition can make previously saved files incompatible.
- Do not store pointers in persisted structs.
- Prefer fixed-size arrays over dynamically allocated memory.

For best results, use compatible data layouts and build environments when persisting data across application versions or platforms.

## Building

`tinconf` is a header-only library and does not require a separate compilation step.

To build the included example:

```bash
cmake -S . -B build -DTINCONF_BUILD_EXAMPLES=ON
cmake --build build
```

To build and run the tests:

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## License

`tinconf` is licensed under the [MIT License](LICENSE).