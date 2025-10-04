/* dual_collector.h - Collect all intermediate dual solutions */

/***********************************************************************
*  This code is part of GLPK (GNU Linear Programming Kit).
*
*  This module collects all dual feasible solutions during dual simplex
*  Phase II iterations.
***********************************************************************/

#ifndef DUAL_COLLECTOR_H
#define DUAL_COLLECTOR_H

typedef struct DUAL_SOLUTION DUAL_SOLUTION;
typedef struct DUAL_COLLECTOR DUAL_COLLECTOR;

struct DUAL_SOLUTION
{     /* Single dual solution snapshot from one iteration */
      int iteration;
      /* iteration number when this solution was recorded */
      double obj_val;
      /* objective function value at this iteration */
      int m;
      /* number of rows (constraints) */
      int n;
      /* number of columns (variables) */
      double *row_dual;  /* double row_dual[1+m]; */
      /* dual values for constraints (simplex multipliers π)
       * row_dual[i] = dual value for i-th constraint, 1 <= i <= m */
      double *col_dual;  /* double col_dual[1+n]; */
      /* reduced costs for variables
       * col_dual[j] = reduced cost for j-th variable, 1 <= j <= n */
};

struct DUAL_COLLECTOR
{     /* Collection of all dual solutions throughout the algorithm */
      int capacity;
      /* allocated capacity (number of solutions that can be stored) */
      int count;
      /* number of solutions currently stored */
      DUAL_SOLUTION *solutions;
      /* array of solution snapshots */
      int m, n;
      /* problem dimensions (fixed for all solutions) */
      int enabled;
      /* flag: 1 = collecting enabled, 0 = disabled */
      int last_iteration;
      /* last iteration number that was collected (to prevent duplicates) */
};

#define dual_collector_create _glp_dual_collector_create
DUAL_COLLECTOR *dual_collector_create(int m, int n, int initial_capacity);
/* create dual solution collector
 * m - number of constraints
 * n - number of variables
 * initial_capacity - initial storage capacity (will grow automatically)
 * returns pointer to collector object */

#define dual_collector_add _glp_dual_collector_add
void dual_collector_add(DUAL_COLLECTOR *dc, int iteration, double obj_val,
      const double row_dual[], const double col_dual[]);
/* add a dual solution snapshot
 * dc - collector object
 * iteration - current iteration number
 * obj_val - objective value
 * row_dual - array of dual values for constraints [1+m]
 * col_dual - array of reduced costs for variables [1+n] */

#define dual_collector_get _glp_dual_collector_get
DUAL_SOLUTION *dual_collector_get(DUAL_COLLECTOR *dc, int index);
/* get solution by index (0-based)
 * dc - collector object
 * index - solution index, 0 <= index < dc->count
 * returns pointer to solution or NULL if index out of range */

#define dual_collector_save_csv _glp_dual_collector_save_csv
void dual_collector_save_csv(DUAL_COLLECTOR *dc, const char *filename);
/* save all solutions to CSV file
 * dc - collector object
 * filename - output file path
 * format: iteration,obj_val,row_1,...,row_m,col_1,...,col_n */

#define dual_collector_save_binary _glp_dual_collector_save_binary
void dual_collector_save_binary(DUAL_COLLECTOR *dc, const char *filename);
/* save all solutions to binary file for fast loading
 * dc - collector object
 * filename - output file path */

#define dual_collector_print_summary _glp_dual_collector_print_summary
void dual_collector_print_summary(DUAL_COLLECTOR *dc);
/* print summary statistics about collected solutions */

#define dual_collector_free _glp_dual_collector_free
void dual_collector_free(DUAL_COLLECTOR *dc);
/* free collector and all solutions
 * dc - collector object to free */

#endif

/* eof */
