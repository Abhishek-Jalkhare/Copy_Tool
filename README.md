# Copy_Tool

A multithreaded command-line file copy utility written in modern C++20, built as part of the C++ mentoring program at EPAM Systems. It copies large files with a reader thread and a writer thread that exchange reusable buffers, and ships with a benchmark tool that compares it against `std::filesystem::copy_file`.

## Features

- Producer-consumer pipeline: one reader thread, one writer thread
- Two-queue buffer design: a queue of free buffers (for the reader) and a queue of filled buffers (for the writer), so memory is recycled instead of reallocated
- Single mutex and single condition variable, with one lock per cycle in each thread
- Safe error propagation between threads with `std::exception_ptr`
- Configurable chunk size and number of buffers
- Input validation with clear error messages
- Benchmark tool with repeated runs, correctness check and parameter sweep

## Requirements

- C++20 compiler (MSVC, GCC or Clang)
- CMake (the project currently declares 4.3 as the minimum; lower it in `CMakeLists.txt` if your CMake is older)
- Boost.Program_Options

## Build

```
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release
```

This produces two executables: `Copy_Tool` and `Benchmark`. Always benchmark a Release build.

## Usage

```
Copy_Tool <source> <destination> [options]
```

| Option | Description | Default |
|---|---|---|
| `-c, --chunk_size <bytes>` | Size of each chunk read or written at a time | 4194304 (4 MiB) |
| `-b, --buffers <n>` | Number of buffers circulating between reader and writer (2 to 1024) | 6 |
| `-f, --force` | Overwrite the destination if it already exists | off |
| `-h, --help` | Show the help message | |

Examples:

```
Copy_Tool big.iso copy.iso
Copy_Tool big.iso copy.iso -f -c 8388608 -b 8
```

Validation rejects: a missing or non-regular source, a destination that is a directory, source and destination being the same file, an existing destination without `-f`, and out-of-range chunk size or buffer count.

## How it works

```
 source file --> [Reader thread] --filled buffers--> [Writer thread] --> destination file
                       ^                                    |
                       +---------- free buffers ------------+
```

1. `copy_file()` allocates a fixed number of buffers and puts them all in the free queue.
2. The reader takes a free buffer, fills it from the source and moves it to the filled queue.
3. The writer takes a filled buffer, writes it to the destination and returns it to the free queue.
4. Each thread does its hand-over and its next fetch in a single critical section, protected by one mutex and signalled through one condition variable.
5. When the reader finishes (end of file or error) or the writer fails, a guard object sets the matching flag and wakes the other thread, so neither can wait forever.
6. Any exception from either thread is stored and rethrown in `main` after both threads are joined.

## Project layout

```
Copy_Tool.h          shared types (Chunk, Params, parser_params) and declarations
main.cpp             entry point: parse, validate, copy, report errors
src/parser.cpp       command-line parsing (Boost.Program_Options)
src/validator.cpp    argument and path validation
src/copy_file.cpp    sets up buffers and threads, collects errors
src/reader.cpp       reader thread
src/writer.cpp       writer thread
benchmark.cpp        benchmark against std::filesystem::copy_file
CMakeLists.txt       build definition
```

## Benchmarking

`Benchmark` needs a built `Copy_Tool` executable and an existing source file.

```
Benchmark --exe <path to Copy_Tool> --src <source file> --dst <temp destination> --runs 5
Benchmark --exe <path to Copy_Tool> --src <source file> --dst <temp destination> --runs 3 --sweep
```

- Runs each method several times and reports median and minimum
- Alternates which method goes first, so neither one always benefits from a warm file cache
- Measures process start-up overhead separately
- Verifies once that the copy is byte-identical to the source
- `--sweep` tests a grid of chunk sizes (256 KiB to 16 MiB) and buffer counts (2 to 16)
- `--args "<extra Copy_Tool options>"` passes extra options to the tool

Use a large file (a few GB) so fixed costs do not dominate, and make sure the same Release build is used for every run.

## Results and limitations

- `std::filesystem::copy_file` is still faster than this tool. Chunk size and buffer count made little difference in the sweep, so they are not what limits it.
- If a copy fails part-way, a partially written destination file is left behind. Writing to a temporary file and renaming it on success would fix this.
- The tool deliberately uses standard C++ only, so it cannot use platform-specific file APIs.

## Ideas for further work

- Copy file segments in parallel with several reader/writer pairs
- Pre-size the destination file with `std::filesystem::resize_file`
- Write to a temporary file and rename on success
- Compare buffered and unbuffered stream setups
