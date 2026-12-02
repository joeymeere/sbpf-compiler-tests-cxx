# sBPF Compiler Tests for C/C++

Companion to the [sBPF compiler test suite](https://github.com/blueshift-gg/sbpf-compiler-tests) supporting builds and tests for C/C++ programs across a compiler matrix, and reporting ELF sizes and CUs

## Installation

Clone the repo:

```bash
git clone --recurse-submodules https://github.com/blueshift-gg/sbpf-compiler-tests-cxx.git
cd sbpf-compiler-tests-cxx
```

Install the dependencies:

```bash
make mollusk sbpf-linker

# export LLVM_BIN=/path/to/llvm/bin
# export GCC_BPF_BIN=/path/to/bpf/bin   # Contains bpf-gcc and bpf-ld
# export SBPF_NATIVE_LINKER=/path/to/sbpf-linker
```

Finally, ensure you have [Platform Tools](https://github.com/anza-xyz/cargo-build-sbf#platform-tools) installed on your system.

## Usage

Run the suite across all toolchains using:

```bash
make run
```

To run with a specific set of toolchains:

```bash
make run ARGS='--profiles=pt157-v3-o2,clang-sbpf-v3-o2,gcc-sbpf-v3-o2'
```

Specific programs can be run with:

```bash
make run ARGS='--programs=counter,escrow'
```

## Compilers

The supported compilers are:

| Compiler + Linker | `-O1` | `-O2` | `-Oz` |
| --- | --- | --- | --- |
| Platform Tools 1.54 Clang + LLD | `pt154-v3-o1` | `pt154-v3-o2` | `pt154-v3-oz` |
| Platform Tools 1.57 Clang + LLD | `pt157-v3-o1` | `pt157-v3-o2` | `pt157-v3-oz` |
| Upstream Clang + `sbpf-linker` | `clang-sbpf-v3-o1` | `clang-sbpf-v3-o2` | `clang-sbpf-v3-oz` |
| BPF GCC + `sbpf-linker` | `gcc-sbpf-v3-o1` | `gcc-sbpf-v3-o2` | `gcc-sbpf-v3-oz` |

## Adding a Program

If you'd like to add a program, you should first add it to the [Rust compiler tests repo](https://github.com/blueshift-gg/sbpf-compiler-tests). Once merged, open a PR here with your implementation. 

If a program exists in the other repo that does not exist here, and does not target some Rust specific feature, then feel free to open a PR to add an implementation for it.
