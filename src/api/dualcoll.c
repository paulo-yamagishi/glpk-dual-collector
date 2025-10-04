/* dualcoll.c - Dual solution collector API wrappers */

/***********************************************************************
*  This code is part of GLPK (GNU Linear Programming Kit).
*
*  This module provides public API wrappers for the dual solution
*  collector functionality.
***********************************************************************/

#include "env.h"
#include "glpk.h"
#include "simplex/dual_collector.h"

/***********************************************************************
*  glp_create_dual_collector - create dual solution collector
*
*  This routine creates a dual solution collector object.
*
*  Parameters:
*  m - number of constraints (rows)
*  n - number of variables (columns)
*  initial_capacity - initial storage capacity
*
*  Returns:
*  Pointer to the created collector object. */

glp_dual_collector *glp_create_dual_collector(int m, int n,
      int initial_capacity)
{     return (glp_dual_collector *)dual_collector_create(m, n,
              initial_capacity);
}

/***********************************************************************
*  glp_dual_collector_count - get number of solutions collected
*
*  This routine returns the number of dual solutions currently stored
*  in the collector.
*
*  Parameters:
*  dc - collector object
*
*  Returns:
*  Number of collected solutions. */

int glp_dual_collector_count(glp_dual_collector *dc)
{     DUAL_COLLECTOR *collector = (DUAL_COLLECTOR *)dc;
      if (collector == NULL) return 0;
      return collector->count;
}

/***********************************************************************
*  glp_dual_collector_get_iteration - get iteration number
*
*  This routine returns the iteration number for a solution at given
*  index.
*
*  Parameters:
*  dc - collector object
*  index - solution index (0-based)
*
*  Returns:
*  Iteration number, or -1 if index out of range. */

int glp_dual_collector_get_iteration(glp_dual_collector *dc, int index)
{     DUAL_SOLUTION *sol = dual_collector_get((DUAL_COLLECTOR *)dc,
              index);
      if (sol == NULL) return -1;
      return sol->iteration;
}

/***********************************************************************
*  glp_dual_collector_get_objval - get objective value
*
*  This routine returns the objective function value for a solution at
*  given index.
*
*  Parameters:
*  dc - collector object
*  index - solution index (0-based)
*
*  Returns:
*  Objective value. */

double glp_dual_collector_get_objval(glp_dual_collector *dc, int index)
{     DUAL_SOLUTION *sol = dual_collector_get((DUAL_COLLECTOR *)dc,
              index);
      if (sol == NULL) return 0.0;
      return sol->obj_val;
}

/***********************************************************************
*  glp_dual_collector_get_row_dual - get dual values for constraints
*
*  This routine retrieves the dual values (simplex multipliers) for
*  constraints at a given iteration.
*
*  Parameters:
*  dc - collector object
*  index - solution index (0-based)
*  row_dual - output array [1+m] to store dual values */

void glp_dual_collector_get_row_dual(glp_dual_collector *dc, int index,
      double row_dual[])
{     DUAL_SOLUTION *sol = dual_collector_get((DUAL_COLLECTOR *)dc,
              index);
      int i;
      if (sol == NULL) return;
      for (i = 0; i <= sol->m; i++)
         row_dual[i] = sol->row_dual[i];
}

/***********************************************************************
*  glp_dual_collector_get_col_dual - get reduced costs
*
*  This routine retrieves the reduced costs for variables at a given
*  iteration.
*
*  Parameters:
*  dc - collector object
*  index - solution index (0-based)
*  col_dual - output array [1+n] to store reduced costs */

void glp_dual_collector_get_col_dual(glp_dual_collector *dc, int index,
      double col_dual[])
{     DUAL_SOLUTION *sol = dual_collector_get((DUAL_COLLECTOR *)dc,
              index);
      int j;
      if (sol == NULL) return;
      for (j = 0; j <= sol->n; j++)
         col_dual[j] = sol->col_dual[j];
}

/***********************************************************************
*  glp_dual_collector_save_csv - save to CSV file
*
*  This routine saves all collected solutions to a CSV file.
*
*  Parameters:
*  dc - collector object
*  filename - output file path */

void glp_dual_collector_save_csv(glp_dual_collector *dc,
      const char *filename)
{     dual_collector_save_csv((DUAL_COLLECTOR *)dc, filename);
}

/***********************************************************************
*  glp_dual_collector_save_binary - save to binary file
*
*  This routine saves all collected solutions to a binary file.
*
*  Parameters:
*  dc - collector object
*  filename - output file path */

void glp_dual_collector_save_binary(glp_dual_collector *dc,
      const char *filename)
{     dual_collector_save_binary((DUAL_COLLECTOR *)dc, filename);
}

/***********************************************************************
*  glp_dual_collector_print_summary - print summary statistics
*
*  This routine prints summary information about the collected
*  solutions.
*
*  Parameters:
*  dc - collector object */

void glp_dual_collector_print_summary(glp_dual_collector *dc)
{     dual_collector_print_summary((DUAL_COLLECTOR *)dc);
}

/***********************************************************************
*  glp_delete_dual_collector - delete collector
*
*  This routine deletes the dual solution collector and frees all
*  associated memory.
*
*  Parameters:
*  dc - collector object to delete */

void glp_delete_dual_collector(glp_dual_collector *dc)
{     dual_collector_free((DUAL_COLLECTOR *)dc);
}

/* eof */
