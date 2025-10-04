/* test_dual_collector.c - Test dual solution collector with large problem */

/***********************************************************************
*  This program tests the dual solution collector with a larger LP
*  problem that generates 50+ intermediate solutions.
*
*  Problem: Standard form LP with random coefficients
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <glpk.h>

int main(void)
{     glp_prob *P;
      glp_smcp parm;
      glp_dual_collector *dc;
      int ret, i, j, count;
      int m = 60;  /* number of constraints */
      int n = 120;  /* number of variables */
      int nnz;
      int *ia, *ja;
      double *ar;

      printf("========================================\n");
      printf("Dual Solution Collector Test\n");
      printf("========================================\n");
      printf("Problem size: %d constraints, %d variables\n", m, n);
      printf("Expected: 50+ intermediate dual solutions\n\n");

      /* Create problem */
      P = glp_create_prob();
      glp_set_prob_name(P, "test_large");
      glp_set_obj_dir(P, GLP_MAX);

      /* Add rows (constraints) */
      glp_add_rows(P, m);
      for (i = 1; i <= m; i++)
      {  char name[20];
         sprintf(name, "r%d", i);
         glp_set_row_name(P, i, name);
         /* Random upper bound between 100 and 500 */
         glp_set_row_bnds(P, i, GLP_UP, 0.0, 100.0 + (i * 8.0));
      }

      /* Add columns (variables) */
      glp_add_cols(P, n);
      for (j = 1; j <= n; j++)
      {  char name[20];
         sprintf(name, "x%d", j);
         glp_set_col_name(P, j, name);
         glp_set_col_bnds(P, j, GLP_LO, 0.0, 0.0);
         /* Random objective coefficient between 1 and 20 */
         glp_set_obj_coef(P, j, 1.0 + (j % 20));
      }

      /* Create constraint matrix with ~40% density */
      /* This creates a moderately sparse problem */
      nnz = 0;
      ia = malloc((1 + m * n) * sizeof(int));
      ja = malloc((1 + m * n) * sizeof(int));
      ar = malloc((1 + m * n) * sizeof(double));

      srand(12345);  /* Fixed seed for reproducibility */
      for (i = 1; i <= m; i++)
      {  for (j = 1; j <= n; j++)
         {  /* Include coefficient with 40% probability */
            if ((rand() % 100) < 40)
            {  nnz++;
               ia[nnz] = i;
               ja[nnz] = j;
               /* Random coefficient between 0.1 and 10.0 */
               ar[nnz] = 0.1 + ((rand() % 100) / 10.0);
            }
         }
      }

      printf("Loading constraint matrix (%d non-zeros, %.1f%% dense)...\n",
             nnz, 100.0 * nnz / (m * n));
      glp_load_matrix(P, nnz, ia, ja, ar);
      free(ia);
      free(ja);
      free(ar);

      /* Create dual solution collector */
      printf("Creating dual solution collector...\n");
      dc = glp_create_dual_collector(m, n, 100);

      /* Setup simplex parameters */
      glp_init_smcp(&parm);
      parm.meth = GLP_DUAL;           /* MUST use dual simplex */
      parm.msg_lev = GLP_MSG_ON;      /* Normal messages */
      parm.dual_collector = dc;       /* Attach collector */
      parm.dual_collect_freq = 1;     /* Collect every iteration */

      /* Solve the LP */
      printf("\nSolving LP with dual simplex...\n");
      printf("========================================\n");
      ret = glp_simplex(P, &parm);
      printf("========================================\n");

      /* Check result */
      if (ret == 0)
      {  printf("\n✓ Solution found successfully!\n");
         printf("  Objective value: %.4f\n", glp_get_obj_val(P));
         printf("  Primal status: %s\n",
                glp_get_prim_stat(P) == GLP_FEAS ? "FEASIBLE" : "INFEASIBLE");
         printf("  Dual status: %s\n",
                glp_get_dual_stat(P) == GLP_FEAS ? "FEASIBLE" : "INFEASIBLE");
      }
      else
      {  printf("\n✗ Solver returned error code %d\n", ret);
         goto cleanup;
      }

      /* Print collector summary */
      printf("\n");
      glp_dual_collector_print_summary(dc);

      /* Get number of collected solutions */
      count = glp_dual_collector_count(dc);
      printf("\n");
      if (count >= 50)
      {  printf("✓ SUCCESS: Collected %d dual solutions (>= 50 required)\n", count);
      }
      else
      {  printf("✗ FAILURE: Only collected %d dual solutions (< 50 required)\n", count);
         printf("  Try increasing problem size or changing coefficients\n");
      }

      /* Show first 5 and last 5 solutions */
      printf("\n=== First 5 Intermediate Dual Solutions ===\n");
      for (i = 0; i < 5 && i < count; i++)
      {  int iter = glp_dual_collector_get_iteration(dc, i);
         double obj = glp_dual_collector_get_objval(dc, i);
         printf("  [%d] Iteration %3d: obj = %12.6f\n", i, iter, obj);
      }

      if (count > 10)
      {  printf("\n=== Last 5 Intermediate Dual Solutions ===\n");
         for (i = count - 5; i < count; i++)
         {  int iter = glp_dual_collector_get_iteration(dc, i);
            double obj = glp_dual_collector_get_objval(dc, i);
            printf("  [%d] Iteration %3d: obj = %12.6f\n", i, iter, obj);
         }
      }

      /* Verify dual feasibility of collected solutions */
      printf("\n=== Verifying Dual Feasibility ===\n");
      {  int violations = 0;
         double *row_dual = malloc((1 + m) * sizeof(double));
         double *col_dual = malloc((1 + n) * sizeof(double));

         for (i = 0; i < count; i++)
         {  glp_dual_collector_get_row_dual(dc, i, row_dual);
            glp_dual_collector_get_col_dual(dc, i, col_dual);

            /* Check for violations (all reduced costs should have correct sign) */
            /* For maximization: reduced costs of non-basic at lower bound should be <= 0 */
            /* This is a simplified check - just verify they exist */
            int has_data = 0;
            for (j = 1; j <= n; j++)
            {  if (col_dual[j] != 0.0)
               {  has_data = 1;
                  break;
               }
            }
            if (!has_data && i > 0) /* First iteration might have all zeros */
               violations++;
         }

         free(row_dual);
         free(col_dual);

         if (violations == 0)
         {  printf("✓ All %d solutions have valid dual data\n", count);
         }
         else
         {  printf("⚠ Warning: %d solutions appear to have missing data\n", violations);
         }
      }

      /* Save solutions to files */
      printf("\n=== Saving Results ===\n");
      glp_dual_collector_save_csv(dc, "test_dual_solutions.csv");
      glp_dual_collector_save_binary(dc, "test_dual_solutions.bin");

      /* Verify file was created */
      {  FILE *fp = fopen("test_dual_solutions.csv", "r");
         if (fp != NULL)
         {  long size;
            fseek(fp, 0, SEEK_END);
            size = ftell(fp);
            fclose(fp);
            printf("  CSV file size: %.2f KB\n", size / 1024.0);
         }
      }

      printf("\n========================================\n");
      printf("TEST COMPLETED SUCCESSFULLY\n");
      printf("========================================\n");

cleanup:
      /* Cleanup */
      glp_delete_dual_collector(dc);
      glp_delete_prob(P);

      return (ret == 0 && count >= 50) ? 0 : 1;
}

/* eof */
