/* dual_collector.c - Collect all intermediate dual solutions */

/***********************************************************************
*  This code is part of GLPK (GNU Linear Programming Kit).
*
*  This module implements collection of dual feasible solutions during
*  dual simplex Phase II iterations.
***********************************************************************/

#include "env.h"
#include "dual_collector.h"
#include <string.h>
#include <stdio.h>

/***********************************************************************
*  dual_collector_create - create dual solution collector
*
*  This routine creates and initializes a dual solution collector.
*
*  Parameters:
*  m - number of constraints (rows)
*  n - number of variables (columns)
*  initial_capacity - initial storage capacity
*
*  Returns:
*  Pointer to the created collector object. */

DUAL_COLLECTOR *dual_collector_create(int m, int n, int initial_capacity)
{     DUAL_COLLECTOR *dc;
      xassert(m >= 0 && n >= 0);
      xassert(initial_capacity > 0);

      dc = talloc(1, DUAL_COLLECTOR);
      dc->capacity = initial_capacity;
      dc->count = 0;
      dc->m = m;
      dc->n = n;
      dc->enabled = 1;
      dc->last_iteration = -1;  /* no iteration collected yet */
      dc->solutions = talloc(initial_capacity, DUAL_SOLUTION);

      return dc;
}

/***********************************************************************
*  dual_collector_add - add a dual solution snapshot
*
*  This routine adds a new dual solution to the collector.
*
*  If the collector is full, it automatically doubles its capacity.
*
*  Parameters:
*  dc - collector object
*  iteration - current iteration number
*  obj_val - objective function value
*  row_dual - dual values for constraints [1+m]
*  col_dual - reduced costs for variables [1+n] */

void dual_collector_add(DUAL_COLLECTOR *dc, int iteration, double obj_val,
      const double row_dual[], const double col_dual[])
{     DUAL_SOLUTION *sol;
      int i;

      xassert(dc != NULL);
      if (!dc->enabled) return;

      /* skip if this iteration was already collected (prevent duplicates) */
      if (iteration == dc->last_iteration)
         return;

      /* expand capacity if needed */
      if (dc->count >= dc->capacity)
      {  int new_capacity = dc->capacity * 2;
         DUAL_SOLUTION *new_solutions;
         new_solutions = talloc(new_capacity, DUAL_SOLUTION);
         memcpy(new_solutions, dc->solutions,
                dc->count * sizeof(DUAL_SOLUTION));
         tfree(dc->solutions);
         dc->solutions = new_solutions;
         dc->capacity = new_capacity;
      }

      /* allocate new solution */
      sol = &dc->solutions[dc->count];
      sol->iteration = iteration;
      sol->obj_val = obj_val;
      sol->m = dc->m;
      sol->n = dc->n;

      /* allocate and copy row duals (simplex multipliers) */
      sol->row_dual = talloc(1 + dc->m, double);
      for (i = 0; i <= dc->m; i++)
         sol->row_dual[i] = row_dual[i];

      /* allocate and copy column duals (reduced costs) */
      sol->col_dual = talloc(1 + dc->n, double);
      for (i = 0; i <= dc->n; i++)
         sol->col_dual[i] = col_dual[i];

      dc->count++;
      dc->last_iteration = iteration;  /* update last collected iteration */
}

/***********************************************************************
*  dual_collector_get - get solution by index
*
*  This routine retrieves a solution snapshot by its index.
*
*  Parameters:
*  dc - collector object
*  index - solution index (0-based)
*
*  Returns:
*  Pointer to solution or NULL if index out of range. */

DUAL_SOLUTION *dual_collector_get(DUAL_COLLECTOR *dc, int index)
{     xassert(dc != NULL);
      if (index < 0 || index >= dc->count)
         return NULL;
      return &dc->solutions[index];
}

/***********************************************************************
*  dual_collector_save_csv - save all solutions to CSV file
*
*  This routine exports all collected solutions to a CSV file.
*
*  Format: iteration,u_T_e,u_1,...,u_m,rc_1,...,rc_n
*  where:
*    u_T_e = dual objective (û^T e)
*    u_i = dual variable for constraint i (GLPK stores negative values)
*    rc_j = reduced cost for variable j (w_j - û^T A_j)
*
*  Parameters:
*  dc - collector object
*  filename - output file path */

void dual_collector_save_csv(DUAL_COLLECTOR *dc, const char *filename)
{     FILE *fp;
      int k, i, j;
      DUAL_SOLUTION *sol;

      xassert(dc != NULL);
      xassert(filename != NULL);

      fp = fopen(filename, "w");
      if (fp == NULL)
      {  xprintf("Error: cannot create file '%s'\n", filename);
         return;
      }

      /* write header */
      fprintf(fp, "iteration,u_T_e");
      for (i = 1; i <= dc->m; i++)
         fprintf(fp, ",u_%d", i);
      for (j = 1; j <= dc->n; j++)
         fprintf(fp, ",rc_%d", j);
      fprintf(fp, "\n");

      /* write data rows */
      for (k = 0; k < dc->count; k++)
      {  sol = &dc->solutions[k];
         fprintf(fp, "%d,%.15g", sol->iteration, sol->obj_val);
         for (i = 1; i <= dc->m; i++)
            fprintf(fp, ",%.15g", sol->row_dual[i]);
         for (j = 1; j <= dc->n; j++)
            fprintf(fp, ",%.15g", sol->col_dual[j]);
         fprintf(fp, "\n");
      }

      fclose(fp);
      xprintf("Dual solutions saved to '%s' (%d iterations)\n",
              filename, dc->count);
}

/***********************************************************************
*  dual_collector_save_binary - save all solutions to binary file
*
*  This routine exports all collected solutions to a binary file for
*  fast loading and analysis.
*
*  Format:
*  - Header: m, n, count
*  - For each solution:
*    - iteration, obj_val
*    - row_dual[1..m]
*    - col_dual[1..n]
*
*  Parameters:
*  dc - collector object
*  filename - output file path */

void dual_collector_save_binary(DUAL_COLLECTOR *dc, const char *filename)
{     FILE *fp;
      int k, i, j;
      DUAL_SOLUTION *sol;

      xassert(dc != NULL);
      xassert(filename != NULL);

      fp = fopen(filename, "wb");
      if (fp == NULL)
      {  xprintf("Error: cannot create file '%s'\n", filename);
         return;
      }

      /* write header */
      fwrite(&dc->m, sizeof(int), 1, fp);
      fwrite(&dc->n, sizeof(int), 1, fp);
      fwrite(&dc->count, sizeof(int), 1, fp);

      /* write solutions */
      for (k = 0; k < dc->count; k++)
      {  sol = &dc->solutions[k];
         fwrite(&sol->iteration, sizeof(int), 1, fp);
         fwrite(&sol->obj_val, sizeof(double), 1, fp);
         fwrite(&sol->row_dual[1], sizeof(double), dc->m, fp);
         fwrite(&sol->col_dual[1], sizeof(double), dc->n, fp);
      }

      fclose(fp);
      xprintf("Dual solutions saved to '%s' (binary, %d iterations)\n",
              filename, dc->count);
}

/***********************************************************************
*  dual_collector_print_summary - print summary statistics
*
*  This routine prints summary information about the collected
*  solutions.
*
*  Parameters:
*  dc - collector object */

void dual_collector_print_summary(DUAL_COLLECTOR *dc)
{     int k;
      DUAL_SOLUTION *sol;
      double obj_min, obj_max;

      xassert(dc != NULL);

      if (dc->count == 0)
      {  xprintf("Dual collector: no solutions collected\n");
         return;
      }

      /* compute statistics */
      obj_min = obj_max = dc->solutions[0].obj_val;
      for (k = 1; k < dc->count; k++)
      {  double obj = dc->solutions[k].obj_val;
         if (obj < obj_min) obj_min = obj;
         if (obj > obj_max) obj_max = obj;
      }

      xprintf("=== Dual Solution Collector Summary ===\n");
      xprintf("Problem size: m=%d, n=%d\n", dc->m, dc->n);
      xprintf("Solutions collected: %d\n", dc->count);
      xprintf("Iteration range: %d - %d\n",
              dc->solutions[0].iteration,
              dc->solutions[dc->count-1].iteration);
      xprintf("Objective range: %.6g - %.6g\n", obj_min, obj_max);
      xprintf("Memory used: %.2f MB\n",
              (dc->count * (sizeof(DUAL_SOLUTION) +
               (dc->m + dc->n + 2) * sizeof(double))) / (1024.0 * 1024.0));
}

/***********************************************************************
*  dual_collector_free - free collector and all solutions
*
*  This routine frees all memory used by the collector and its
*  solutions.
*
*  Parameters:
*  dc - collector object to free */

void dual_collector_free(DUAL_COLLECTOR *dc)
{     int k;

      if (dc == NULL) return;

      /* free all solution arrays */
      for (k = 0; k < dc->count; k++)
      {  tfree(dc->solutions[k].row_dual);
         tfree(dc->solutions[k].col_dual);
      }

      /* free solutions array and collector */
      tfree(dc->solutions);
      tfree(dc);
}

/* eof */
