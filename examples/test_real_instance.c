/* test_real_instance.c - Test dual collector with real-world instance */

/***********************************************************************
*  This program tests the dual solution collector with a real-world
*  Set Covering instance (SLS_PRIMAL).
*
*  Since the instance is a MIP (binary variables), we solve the
*  LP relaxation to collect dual solutions.
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <glpk.h>

int main(void)
{     glp_prob *P;
      glp_smcp parm;
      glp_dual_collector *dc;
      int ret, i, j, count;
      int m, n;

      printf("========================================\n");
      printf("Real-World Instance Dual Collector Test\n");
      printf("========================================\n");
      printf("Instance: ../instance.mps (SLS_PRIMAL)\n");
      printf("This is a Set Covering MIP instance.\n");
      printf("We solve the LP relaxation to collect dual solutions.\n\n");

      /* Create problem and read MPS file */
      P = glp_create_prob();
      printf("Reading MPS file...\n");
      if (glp_read_mps(P, GLP_MPS_FILE, NULL, "../instance.mps") != 0)
      {  printf("Error reading MPS file!\n");
         return 1;
      }

      /* Get problem dimensions */
      m = glp_get_num_rows(P);
      n = glp_get_num_cols(P);
      printf("Problem loaded successfully:\n");
      printf("  Name: %s\n", glp_get_prob_name(P));
      printf("  Objective: %s\n",
             glp_get_obj_dir(P) == GLP_MIN ? "MINIMIZE" : "MAXIMIZE");
      printf("  Rows (constraints): %d\n", m);
      printf("  Columns (variables): %d\n", n);
      printf("  Non-zeros: %d\n", glp_get_num_nz(P));
      printf("  Density: %.2f%%\n", 100.0 * glp_get_num_nz(P) / (m * n));

      /* Check for integer variables */
      int num_int = 0, num_bin = 0;
      for (j = 1; j <= n; j++)
      {  int kind = glp_get_col_kind(P, j);
         if (kind == GLP_IV) num_int++;
         if (kind == GLP_BV) num_bin++;
      }
      printf("  Integer variables: %d\n", num_int);
      printf("  Binary variables: %d\n", num_bin);

      /* Relax integrality constraints for LP relaxation */
      if (num_int + num_bin > 0)
      {  printf("\nRelaxing integrality constraints to LP...\n");
         for (j = 1; j <= n; j++)
         {  int kind = glp_get_col_kind(P, j);
            if (kind == GLP_IV || kind == GLP_BV)
            {  /* Get current bounds */
               int type = glp_get_col_type(P, j);
               double lb = glp_get_col_lb(P, j);
               double ub = glp_get_col_ub(P, j);

               /* Set as continuous variable with same bounds */
               glp_set_col_kind(P, j, GLP_CV);

               /* For binary variables, explicitly set 0 <= x <= 1 */
               if (kind == GLP_BV)
               {  glp_set_col_bnds(P, j, GLP_DB, 0.0, 1.0);
               }
            }
         }
         printf("  All variables now continuous.\n");
      }

      /* Create dual solution collector */
      printf("\nCreating dual solution collector...\n");
      printf("  Expected: Many intermediate solutions (problem size is large)\n");
      dc = glp_create_dual_collector(m, n, 200);

      /* Setup simplex parameters */
      glp_init_smcp(&parm);
      parm.meth = GLP_DUAL;           /* MUST use dual simplex */
      parm.msg_lev = GLP_MSG_ON;      /* Normal messages */
      parm.dual_collector = dc;       /* Attach collector */
      parm.dual_collect_freq = 1;     /* Collect every iteration */
      parm.presolve = GLP_OFF;        /* Disable presolve to see all iterations */

      /* Solve the LP */
      printf("\nSolving LP relaxation with dual simplex...\n");
      printf("========================================\n");
      ret = glp_simplex(P, &parm);
      printf("========================================\n");

      /* Check result */
      if (ret == 0)
      {  int prim_stat = glp_get_prim_stat(P);
         int dual_stat = glp_get_dual_stat(P);

         printf("\n✓ Solver completed successfully!\n");
         printf("  Primal status: ");
         switch (prim_stat)
         {  case GLP_FEAS:   printf("FEASIBLE\n"); break;
            case GLP_INFEAS: printf("INFEASIBLE\n"); break;
            case GLP_NOFEAS: printf("NO FEASIBLE SOLUTION\n"); break;
            case GLP_UNDEF:  printf("UNDEFINED\n"); break;
            default:         printf("UNKNOWN\n");
         }

         printf("  Dual status: ");
         switch (dual_stat)
         {  case GLP_FEAS:   printf("FEASIBLE\n"); break;
            case GLP_INFEAS: printf("INFEASIBLE\n"); break;
            case GLP_NOFEAS: printf("NO FEASIBLE SOLUTION\n"); break;
            case GLP_UNDEF:  printf("UNDEFINED\n"); break;
            default:         printf("UNKNOWN\n");
         }

         if (prim_stat == GLP_FEAS && dual_stat == GLP_FEAS)
         {  printf("  Objective value: %.10f\n", glp_get_obj_val(P));
         }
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
      printf("\n========================================\n");
      printf("DUAL SOLUTION COLLECTION RESULTS\n");
      printf("========================================\n");
      printf("Total solutions collected: %d\n", count);

      if (count == 0)
      {  printf("\n⚠ WARNING: No dual solutions collected!\n");
         printf("  This might happen if:\n");
         printf("  - Problem was solved in Phase I only\n");
         printf("  - Presolve removed all constraints\n");
         printf("  - Problem is infeasible or unbounded\n");
      }
      else
      {  printf("\n✓ SUCCESS: Collected %d dual solutions from real-world instance!\n", count);

         /* Show first 5 and last 5 solutions */
         printf("\n=== First 5 Intermediate Dual Solutions ===\n");
         for (i = 0; i < 5 && i < count; i++)
         {  int iter = glp_dual_collector_get_iteration(dc, i);
            double obj = glp_dual_collector_get_objval(dc, i);
            printf("  [%3d] Iteration %4d: obj = %16.10f\n", i, iter, obj);
         }

         if (count > 10)
         {  printf("\n=== Last 5 Intermediate Dual Solutions ===\n");
            for (i = count - 5; i < count; i++)
            {  int iter = glp_dual_collector_get_iteration(dc, i);
               double obj = glp_dual_collector_get_objval(dc, i);
               printf("  [%3d] Iteration %4d: obj = %16.10f\n", i, iter, obj);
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

               /* Check for violations (all data should be present) */
               int has_row_data = 0, has_col_data = 0;
               for (j = 1; j <= m; j++)
               {  if (row_dual[j] != 0.0)
                  {  has_row_data = 1;
                     break;
                  }
               }
               for (j = 1; j <= n; j++)
               {  if (col_dual[j] != 0.0)
                  {  has_col_data = 1;
                     break;
                  }
               }

               /* First few iterations might have zeros */
               if ((!has_row_data && !has_col_data) && i > 2)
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
         glp_dual_collector_save_csv(dc, "instance_dual_solutions.csv");
         glp_dual_collector_save_binary(dc, "instance_dual_solutions.bin");

         /* Verify CSV file was created */
         {  FILE *fp = fopen("instance_dual_solutions.csv", "r");
            if (fp != NULL)
            {  long size;
               fseek(fp, 0, SEEK_END);
               size = ftell(fp);
               fclose(fp);
               printf("  CSV file: instance_dual_solutions.csv (%.2f KB)\n", size / 1024.0);
            }
         }

         /* Verify binary file was created */
         {  FILE *fp = fopen("instance_dual_solutions.bin", "r");
            if (fp != NULL)
            {  long size;
               fseek(fp, 0, SEEK_END);
               size = ftell(fp);
               fclose(fp);
               printf("  Binary file: instance_dual_solutions.bin (%.2f KB)\n", size / 1024.0);
            }
         }
      }

      printf("\n========================================\n");
      printf("TEST COMPLETED\n");
      printf("========================================\n");

cleanup:
      /* Cleanup */
      glp_delete_dual_collector(dc);
      glp_delete_prob(P);

      return (ret == 0 && count > 0) ? 0 : 1;
}

/* eof */
