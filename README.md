# M-component hypregraph and redundant augmentation

This project is a C++ implementation of some of the most important algorithms regarding the (k,l)-sparsity matroids. Given a graph, we can find a maximal 
(k,l)-sparse subgraph, the (k,l)-M-component hypergraph, or a minimal edge-set that makes a (k,l)-tight (hyper)graph (k,l)-redundant. All of these algorithms run in 
O(|V|^2+|E|) time, which is O(|V|^2) in case of simple graphs. 

### Theory

The theoretical background of these algorithms is presented in the papers [Sparse graphs and an augmentation problem](https://link.springer.com/article/10.1007/s10107-021-01689-0) 
and [Globally rigid augmentation of rigid graphs](https://egres.elte.hu/tr/egres-21-04.pdf) Section 3. This implementation is desribed in details in the [PhD dissertation](Papers/Mihalyko_Andras_PhD_updated.pdf) of András Mihálykó, Chapter 8.  

### Usage

The code is tested with C++14. 
The sources are in `src/`, the unit tests in `test/`. Build with CMake (3.20+):

```
cmake -S . -B build
cmake --build build
```

The build type defaults to Release. The unit tests need [GoogleTest](https://github.com/google/googletest), which is found with `find_package(GTest)` 
(e.g. a system installation, or pass `-DGTEST_ROOT=<path>`). To build without tests, add `-DBUILD_TESTING=OFF` to the first command.

The driver (src/main.cpp) accepts two parameters, k and l. Default value is (k,l) = (2,3). For example running

>./build/rigidAugmentations 1 1 

will work on the (1,1)-sparsity matroid, (i.e. graphical matroid, aka tree).

The program reads the graph in edge-list form from the standard input and writes to the standard input. 

### Unit tests

The tests use GoogleTest. Either install it on the system and use the build above, or get it with [Conan 2](https://conan.io) (see `conanfile.txt`):

```
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release
```

(With CMake older than 3.23, use `cmake -S . -B build/Release -DCMAKE_TOOLCHAIN_FILE=build/Release/generators/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release` instead of the presets.)

Run the tests with CTest from the build directory (`build`, or `build/Release` with Conan), or with `ctest --preset conan-release`:

```
ctest --test-dir build --output-on-failure
```

or run the test binary directly, which also accepts the GoogleTest flags:

```
./build/test/unit_tests
./build/test/unit_tests --gtest_filter='M_compHyperGraphTest.*'
```

Tests whose name starts with `Bug` document known, not yet fixed bugs and are expected to fail until the bug is fixed. 
To run only the rest, use `--gtest_filter='-*Bug*'` (or `ctest -E Bug`).

### Contribution

The code is under construction, some features are still missing. Any remark on bugs, realization, style or any other contribution is highly appreciated. 
