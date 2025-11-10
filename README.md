# GLPK with Dual Solution Collector

This is a fork of [GLPK (GNU Linear Programming Kit)](http://www.gnu.org/software/glpk/) version 5.0 with an added **Dual Solution Collector** feature for extracting intermediate dual feasible solutions during dual simplex optimization.

## New Feature: Dual Solution Collector

The dual solution collector captures all intermediate dual feasible solutions generated during dual simplex Phase II iterations. This is useful for:

- **Reduced-cost fixing** (strong fixing) in integer programming
- **Warm-starting** branch-and-bound with dual information
- **Cut generation** based on dual solutions
- **Analysis** of dual simplex algorithm behavior
- **Dual trajectory** studies in optimization research

### Key Benefits

- **All dual solutions are feasible**: Every collected solution satisfies dual constraints
- **Zero overhead when disabled**: No performance impact if not used
- **Automatic capacity management**: Storage grows dynamically as needed
- **Multiple export formats**: CSV (human-readable) and binary (fast)

## Quick Start: Using Your .mps/.lp File

If you already have a problem file, you can collect dual solutions in just 3 steps:

```bash
# 1. Build the project
autoreconf -fi && ./configure && make

# 2. Run the dual collector with your file
./examples/dual_collect your_problem.mps [output.csv]
# Also supports: .lp (CPLEX LP format) and .glp (GLPK format)
# Optional: Specify output filename (defaults to dual_solutions.csv)

# 3. View results
cat dual_solutions.csv
```

**Try it with the included example:**
```bash
./examples/dual_collect examples/plan.mps

# Or with a custom output filename:
./examples/dual_collect examples/plan.mps my_results.csv
```

This automatically:
- Detects the file format from the extension
- Solves using dual simplex with collection enabled
- Exports all intermediate dual solutions to `dual_solutions.csv` (or custom filename if specified)

### Alternative: Simple Text Output (Dual Variables Only)

For algorithm implementation, you may only need the dual variables (simplex multipliers) without the reduced costs. Use `dual_collect_simple` for a clean text format:

```bash
# Build (if not already done)
make

# Compile the simple collector
gcc -o examples/dual_collect_simple examples/dual_collect_simple.c \
    -I./src ./src/.libs/libglpk.a -lm

# Run with your problem file and specify output file
./examples/dual_collect_simple your_problem.mps duals.txt

# View results (tab-separated: iteration, obj_val, u_1, ..., u_m)
cat duals.txt
```

**Output format:**
```
iteration   obj_val   u_1   u_2   ...   u_m
iteration   obj_val   u_1   u_2   ...   u_m
...
```

Each line contains one intermediate dual solution with only the dual variables (no reduced costs), making it easier to parse for algorithm implementations.

## Installation

### Building from Source

```bash
autoreconf -fi
./configure
make
sudo make install
```

This will install the GLPK library with dual solution collection support.

### Compiling Your Programs

```bash
gcc -o myprogram myprogram.c -lglpk
```

## API Reference

### Types

```c
typedef struct glp_dual_collector glp_dual_collector;
```

Opaque type for the dual solution collector.

### Functions

#### Create/Destroy

```c
glp_dual_collector *glp_create_dual_collector(int m, int n, int initial_capacity);
```

Creates a new dual solution collector.
- `m`: Number of constraints (rows)
- `n`: Number of variables (columns)
- `initial_capacity`: Initial storage capacity (e.g., 100)
- Returns: Pointer to collector object

```c
void glp_delete_dual_collector(glp_dual_collector *dc);
```

Frees all memory used by the collector.

#### Query

```c
int glp_dual_collector_count(glp_dual_collector *dc);
```

Returns the number of dual solutions collected.

```c
int glp_dual_collector_get_iteration(glp_dual_collector *dc, int index);
```

Returns the iteration number for solution at `index` (0-based).

```c
double glp_dual_collector_get_objval(glp_dual_collector *dc, int index);
```

Returns the dual objective value for solution at `index`.

```c
void glp_dual_collector_get_row_dual(glp_dual_collector *dc, int index, double row_dual[]);
```

Retrieves dual variables (simplex multipliers π) for solution at `index`.
- `row_dual[]`: Array of size `[1+m]` to store values (1-indexed)

```c
void glp_dual_collector_get_col_dual(glp_dual_collector *dc, int index, double col_dual[]);
```

Retrieves reduced costs for solution at `index`.
- `col_dual[]`: Array of size `[1+n]` to store values (1-indexed)

#### Export

```c
void glp_dual_collector_save_csv(glp_dual_collector *dc, const char *filename);
```

Exports all solutions to CSV file.

```c
void glp_dual_collector_save_binary(glp_dual_collector *dc, const char *filename);
```

Exports all solutions to binary file (faster for large datasets).

```c
void glp_dual_collector_print_summary(glp_dual_collector *dc);
```

Prints summary statistics to console.

## Usage Example

```c
#include <stdio.h>
#include <glpk.h>

int main(void)
{
    glp_prob *P;
    glp_smcp parm;
    glp_dual_collector *dc;
    int m, n;

    /* Create and setup LP problem */
    P = glp_create_prob();
    glp_read_mps(P, GLP_MPS_FILE, NULL, "problem.mps");

    m = glp_get_num_rows(P);
    n = glp_get_num_cols(P);

    /* Create dual solution collector */
    dc = glp_create_dual_collector(m, n, 100);

    /* Configure simplex solver */
    glp_init_smcp(&parm);
    parm.meth = GLP_DUAL;           /* MUST use dual simplex */
    parm.msg_lev = GLP_MSG_ON;      /* Show messages */
    parm.dual_collector = dc;       /* Attach collector */
    parm.dual_collect_freq = 1;     /* Collect every iteration */

    /* Solve LP */
    glp_simplex(P, &parm);

    /* Print summary */
    glp_dual_collector_print_summary(dc);

    /* Export to CSV */
    glp_dual_collector_save_csv(dc, "dual_solutions.csv");

    /* Access individual solutions */
    int count = glp_dual_collector_count(dc);
    for (int i = 0; i < count; i++)
    {
        int iter = glp_dual_collector_get_iteration(dc, i);
        double obj = glp_dual_collector_get_objval(dc, i);
        printf("Solution %d: iteration %d, obj = %.6f\n", i, iter, obj);
    }

    /* Cleanup */
    glp_delete_dual_collector(dc);
    glp_delete_prob(P);

    return 0;
}
```

See `examples/dual_collector_example.c` for a complete, self-contained example.

## CSV Output Format

The CSV file contains one row per collected dual solution:

```
iteration,u_T_e,u_1,u_2,...,u_m,rc_1,rc_2,...,rc_n
```

### Columns

- **iteration**: Simplex iteration number when solution was collected
- **u_T_e**: Dual objective value (û^T e)
- **u_i**: Dual variable for constraint i (GLPK stores as negative for ≥ constraints)
- **rc_j**: Reduced cost for variable j (w_j - û^T A_j)

### Notation

For a minimization LP:
- **Primal**: min c^T x  s.t.  Ax ≥ b, x ≥ 0
- **Dual**: max b^T π  s.t.  A^T π ≤ c

Where:
- **e** = vector of all ones (RHS)
- **û** = feasible dual solution (simplex multipliers)
- **w** = objective coefficients
- **A** = constraint matrix

## Use Case: Strong Fixing

The collected dual solutions can be used for reduced-cost fixing (strong fixing) in integer programming:

```python
import pandas as pd

# Load dual solutions
df = pd.read_csv('dual_solutions.csv')

# For each intermediate dual solution
for _, row in df.iterrows():
    u_T_e = row['u_T_e']

    # For each variable j
    for j in range(1, n+1):
        rc_j = row[f'rc_{j}']

        # Compute û^T A_j efficiently
        u_T_A_j = w[j] - rc_j

        # Evaluate fixing condition
        if (u_T_e - u_T_A_j) > UB - w[j]:
            # Fix variable z_j = 0
            print(f"Variable {j} can be fixed at 0")
```

The `rc_j` column provides `w_j - û^T A_j` directly, avoiding expensive matrix-vector multiplication.

## Important Notes

1. **Dual simplex only**: Collection only works with `parm.meth = GLP_DUAL`
2. **LP problems only**: Dual solutions are collected during LP optimization (MIP requires LP relaxation)
3. **Phase II only**: Collection starts after Phase I completes (dual feasibility achieved)
4. **No duplicates**: Same iteration is never collected twice
5. **Dual feasibility validation recommended**: Not all intermediate solutions are guaranteed to be fully dual feasible due to transient states during basis updates. Testing on large problems shows that approximately 2.7% of collected solutions may exhibit temporary inconsistencies where the sum of dual variables does not exactly equal the reported objective value. For critical applications such as reduced-cost fixing, validate dual feasibility in post-processing by checking that `sum(u_i) = objective` within a tolerance (e.g., 1e-6). This validation ensures that only mathematically consistent dual solutions are used for downstream operations.

## Troubleshooting

### "Undefined Symbol" Error on Linux

If you get `undefined symbol: glp_create_dual_collector` or similar errors, this means your program is linking against a GLPK library that doesn't have the dual collector feature. Common causes:

#### 1. Using System-Installed GLPK

The most common issue is linking against a system-installed GLPK instead of your custom-built version.

**Diagnosis**:
```bash
# Check which library the linker finds
gcc -lglpk -Wl,--verbose 2>&1 | grep succeeded | grep glpk

# Check if the library has dual collector symbols
nm -D /usr/lib/x86_64-linux-gnu/libglpk.so | grep glp_create_dual_collector
# (or wherever your system GLPK is installed)
```

**Solution - Static Linking** (Recommended):
```bash
# Link directly against the built static library
gcc -o myprogram myprogram.c /path/to/glpk-dual-collector/src/.libs/libglpk.a -lm
```

**Solution - Specify Include/Library Paths**:
```bash
gcc -o myprogram myprogram.c \
    -I/path/to/glpk-dual-collector/src \
    -L/path/to/glpk-dual-collector/src/.libs \
    -lglpk -lm
```

#### 2. Runtime Library Path (Shared Libraries)

If using shared libraries, ensure the runtime linker finds the correct version:

```bash
# Check which library is loaded at runtime
ldd ./myprogram | grep glpk

# Set LD_LIBRARY_PATH if needed
export LD_LIBRARY_PATH=/path/to/glpk-dual-collector/src/.libs:$LD_LIBRARY_PATH
./myprogram
```

#### 3. Verify Your Built Library

**Quick Test** - Use the verification program:
```bash
cd /path/to/glpk-dual-collector
gcc -o verify examples/verify_dual_collector.c -I./src ./src/.libs/libglpk.a -lm
./verify
```

If successful, you'll see "SUCCESS: All dual collector functions work!"

**Manual Check** - Check symbols in the library:
```bash
cd /path/to/glpk-dual-collector
nm src/.libs/libglpk.a | grep glp_create_dual_collector
# Should show: T glp_create_dual_collector

# For shared library (.so)
nm -D src/.libs/libglpk.so | grep glp_create_dual_collector
```

#### 4. Clean Rebuild

If you recently pulled updates, do a clean rebuild:

```bash
make clean
autoreconf -fi
./configure
make
```

## Compilation

### Build Example

```bash
gcc -o example examples/dual_collector_example.c -I./src -lglpk
./example
```

### From Source (Development)

```bash
autoreconf -fi
./configure
make
cd examples
gcc -o dual_example dual_collector_example.c -I../src ../src/.libs/libglpk.a -lm
./dual_example
```

## Original GLPK

This fork is based on GLPK 5.0. For the original GLPK documentation and source code, see:
- Website: http://www.gnu.org/software/glpk/
- Documentation: http://www.gnu.org/software/glpk/glpk.html

## License

GLPK is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

See the file `COPYING` for the complete GNU General Public License.

## Author

Dual Solution Collector feature developed by Paulo Yamagishi.

Original GLPK: Copyright (C) 2000-2020 Free Software Foundation, Inc.
