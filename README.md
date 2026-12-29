# Matrix multiplication performance

How fast can you multiply two large matrices? This project writes the same calculation in several ways, from a single CPU core to a data centre GPU, and times each one on a supercomputer.

It was coursework at the University of Algarve in 2024. The project is finished and no longer maintained.

## Results

All times are in seconds and lower is better. Each is the average of 30 runs, and covers the multiplication only, without reading, writing or copying data. MPI and hybrid rows show the slowest process, because the work is only finished when every process is.

### Handwritten versions

Whole numbers (`int`). The speed-up compares each version with one CPU core at 4096 × 4096.

| Version | Hardware | 4096 × 4096 | 8192 × 8192 | Speed-up |
| --- | --- | ---: | ---: | ---: |
| [Serial](serial) | 1 CPU core | 43.04 | not measured | 1× |
| [OpenMP](openmp) | 96 threads, 1 node | 5.54 | 171.61 | 8× |
| [MPI](mpi) | 192 processes, 2 nodes | 4.21 | 151.56 | 10× |
| [Hybrid](hybrid) (MPI + OpenMP) | 32 processes × 6 threads, 2 nodes | 4.34 | not measured | 10× |
| [CUDA](gpu) | 1 NVIDIA T4 | 0.135 | 1.136 | 319× |
| [CUDA](gpu) | 1 NVIDIA V100 | 0.040 | 0.521 | 1,066× |
| [CUDA](gpu) | 1 NVIDIA A100 | 0.026 | 0.213 | 1,685× |

### Handwritten code against a library

Decimal numbers (`double`), on the same kind of CPU node.

| Version | Hardware | 4096 × 4096 | 8192 × 8192 |
| --- | --- | ---: | ---: |
| Handwritten OpenMP | 96 threads, 1 node | 44.83 | 433.29 |
| OpenBLAS | 96 threads, 1 node | 0.175 | 1.113 |
| OpenBLAS + MPI | 32 processes × 6 threads, 2 nodes | 0.102 | 0.923 |

### What this shows

- **How the code uses each core matters more than how many cores it has.** At 8192 × 8192, OpenBLAS was 389 times faster than the handwritten loops on the same number of cores. It arranges the work around the CPU cache and vector instructions, while the loops read the second matrix column by column.
- **More cores gave limited returns.** Going from 1 core to 96 threads made the handwritten version only 8 times faster.
- **A second node helped less than expected.** At 8192 × 8192, doubling the cores with MPI cut the time by only 12%.
- **GPUs suit this problem very well.** One A100 was about 165 times faster than two full CPU nodes running the handwritten MPI version at 4096 × 4096.

The cluster node whose details were saved has two 48-core AMD EPYC 7643 processors. Hardware details are in [logs](logs), and the raw timings are in each version's `logs/final` folder.

## Known problems with the measurements

Reviewing the project in December 2026 turned up mistakes in the original code. The logs are unchanged, and nobody has repeated the measurements since.

**Runs left out of the tables because they are not valid:**

- **The GPU library (cuBLAS) was never measured.** The script built the handwritten version by mistake, so the `4-cudablas-*` logs do not show cuBLAS. The same happened to the serial `blas-*` logs.
- **GPU runs with `double`.** The code reserved half the memory it needed.
- **GPU tile widths other than 32, and matrices smaller than 32 × 32.** The thread layout was fixed at 32 × 32.
- **Two T4 GPUs.** The code only ever used one of them.
- **Times for single processes in the older MPI versions.** Some were stored in the wrong place, so a few are impossible values.

**Limits of the runs in the tables:**

- **The results of the multiplications were not checked.** The test data generator had a bug that could leave stray or missing values in the input files. The GPU, MPI and hybrid versions also read the second matrix from the wrong place for all but the largest size. The number of calculations depends only on the matrix size, so the times should still be comparable, but this was not checked.
- **Large `int` results do not fit.** From about 8192 × 8192, some sums are too big for a 32-bit whole number. This is still the case, so use `double` when the answers matter.

Apart from that size limit, these mistakes have since been fixed in the code. Every version now gives the same answers as NumPy for matrices up to 512 × 512, tested on one PC with an NVIDIA RTX 5070. The job scripts were tested there too, but not on the cluster itself.

## Try it

You need GCC with OpenMP. This multiplies two random 1024 × 1024 matrices with 8 threads:

```bash
gcc -O3 src/generate_matrix.c -o generate_matrix
./generate_matrix matrix.bin

gcc -O3 -fopenmp -DTHREADS=8 -DNRUNS=5 openmp/src/multiply_matrix_dyn.c -o multiply_openmp
./multiply_openmp matrix.bin times.log result.log
cat times.log
```

Change the size with `-DSIZE` when building the generator, and use the same value for both `-DSIZE` and `-DMAX_SIZE` when building the multiplication. Choose the number type in both with `-DMATRIX_TYPE=int`, `float` or `double`.

The `c_run*.sh` scripts in each `scripts` folder are SLURM jobs for the Cirrus cluster. Run them from inside that folder with the number type, the smallest and largest size as powers of two, and the number of runs:

```bash
sbatch c_run.sh double 5 12 30
```

## Folders

| Folder | Contents |
| --- | --- |
| [serial](serial) | One CPU core, plus an OpenBLAS version |
| [openmp](openmp) | Threads on one node, plus OpenBLAS versions |
| [mpi](mpi) | Processes spread over several nodes |
| [hybrid](hybrid) | MPI between nodes and OpenMP inside them, plus an OpenBLAS version |
| [gpu](gpu) | CUDA with 32 × 32 tiles, plus a cuBLAS version |
| [src](src) | Test data generator and GPU information tool |
| [scripts](scripts), [logs](logs) | Hardware details of the machines used |
