/* dual_collector_example.c - Example of collecting intermediate dual solutions */

/***********************************************************************
*  This example demonstrates how to collect all intermediate dual
*  feasible solutions during the dual simplex Phase II iterations.
*
*  The program solves a simple LP and collects all dual solutions.
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <glpk.h>

int main(int argc, char *argv[])
{     glp_prob *P;
      glp_smcp parm;
      glp_dual_collector *dc;
      const char *csv_file;
      const char *bin_file;
      int ret, i, count;

      /* Parse command line arguments */
      csv_file = (argc >= 2) ? argv[1] : "dual_solutions.csv";
      bin_file = (argc >= 3) ? argv[2] : "dual_solutions.bin";

      /* Create problem:
       *   maximize z = 10*x1 + 6*x2 + 4*x3
       *   subject to:
       *      x1 + x2 + x3 <= 100
       *      10*x1 + 4*x2 + 5*x3 <= 600
       *      2*x1 + 2*x2 + 6*x3 <= 300
       *      x1, x2, x3 >= 0
       */

      P = glp_create_prob();
      glp_set_prob_name(P, "example");
      glp_set_obj_dir(P, GLP_MAX);

      /* Add rows (constraints) */
      glp_add_rows(P, 3);
      glp_set_row_name(P, 1, "c1");
      glp_set_row_bnds(P, 1, GLP_UP, 0.0, 100.0);
      glp_set_row_name(P, 2, "c2");
      glp_set_row_bnds(P, 2, GLP_UP, 0.0, 600.0);
      glp_set_row_name(P, 3, "c3");
      glp_set_row_bnds(P, 3, GLP_UP, 0.0, 300.0);

      /* Add columns (variables) */
      glp_add_cols(P, 3);
      glp_set_col_name(P, 1, "x1");
      glp_set_col_bnds(P, 1, GLP_LO, 0.0, 0.0);
      glp_set_obj_coef(P, 1, 10.0);
      glp_set_col_name(P, 2, "x2");
      glp_set_col_bnds(P, 2, GLP_LO, 0.0, 0.0);
      glp_set_obj_coef(P, 2, 6.0);
      glp_set_col_name(P, 3, "x3");
      glp_set_col_bnds(P, 3, GLP_LO, 0.0, 0.0);
      glp_set_obj_coef(P, 3, 4.0);

      /* Load constraint matrix */
      {  int ia[1+9], ja[1+9];
         double ar[1+9];
         ia[1] = 1, ja[1] = 1, ar[1] = 1.0;   /* a[1,1] =  1 */
         ia[2] = 1, ja[2] = 2, ar[2] = 1.0;   /* a[1,2] =  1 */
         ia[3] = 1, ja[3] = 3, ar[3] = 1.0;   /* a[1,3] =  1 */
         ia[4] = 2, ja[4] = 1, ar[4] = 10.0;  /* a[2,1] = 10 */
         ia[5] = 2, ja[5] = 2, ar[5] = 4.0;   /* a[2,2] =  4 */
         ia[6] = 2, ja[6] = 3, ar[6] = 5.0;   /* a[2,3] =  5 */
         ia[7] = 3, ja[7] = 1, ar[7] = 2.0;   /* a[3,1] =  2 */
         ia[8] = 3, ja[8] = 2, ar[8] = 2.0;   /* a[3,2] =  2 */
         ia[9] = 3, ja[9] = 3, ar[9] = 6.0;   /* a[3,3] =  6 */
         glp_load_matrix(P, 9, ia, ja, ar);
      }

      /* Create dual solution collector */
      printf("Creating dual solution collector...\n");
      dc = glp_create_dual_collector(
            glp_get_num_rows(P),  /* m = 3 constraints */
            glp_get_num_cols(P),  /* n = 3 variables */
            100);                  /* initial capacity for 100 solutions */

      /* Setup simplex parameters */
      glp_init_smcp(&parm);
      parm.meth = GLP_DUAL;           /* MUST use dual simplex */
      parm.msg_lev = GLP_MSG_ALL;     /* show all messages */
      parm.dual_collector = dc;       /* attach collector */
      parm.dual_collect_freq = 1;     /* collect every iteration */

      /* Solve the LP */
      printf("\nSolving LP with dual simplex...\n");
      printf("========================================\n");
      ret = glp_simplex(P, &parm);
      printf("========================================\n");

      /* Check result */
      if (ret == 0)
      {  printf("\nOptimal solution found!\n");
         printf("Objective value: %.2f\n", glp_get_obj_val(P));
         printf("x1 = %.2f\n", glp_get_col_prim(P, 1));
         printf("x2 = %.2f\n", glp_get_col_prim(P, 2));
         printf("x3 = %.2f\n", glp_get_col_prim(P, 3));
      }
      else
      {  printf("\nSolver returned error code %d\n", ret);
         goto cleanup;
      }

      /* Print collector summary */
      printf("\n");
      glp_dual_collector_print_summary(dc);

      /* Get number of collected solutions */
      count = glp_dual_collector_count(dc);
      printf("\nCollected %d dual solutions\n", count);

      /* Print details of each collected solution */
      printf("\n=== All Intermediate Dual Solutions ===\n");
      for (i = 0; i < count; i++)
      {  int iter = glp_dual_collector_get_iteration(dc, i);
         double obj = glp_dual_collector_get_objval(dc, i);
         double *row_dual = malloc((1 + glp_get_num_rows(P)) * sizeof(double));
         double *col_dual = malloc((1 + glp_get_num_cols(P)) * sizeof(double));
         int j;

         glp_dual_collector_get_row_dual(dc, i, row_dual);
         glp_dual_collector_get_col_dual(dc, i, col_dual);

         printf("\nIteration %d: obj = %.6f\n", iter, obj);
         printf("  Row duals (π): ");
         for (j = 1; j <= glp_get_num_rows(P); j++)
            printf("%.4f ", row_dual[j]);
         printf("\n  Col duals (reduced costs): ");
         for (j = 1; j <= glp_get_num_cols(P); j++)
            printf("%.4f ", col_dual[j]);
         printf("\n");

         free(row_dual);
         free(col_dual);
      }

      /* Save solutions to CSV file */
      printf("\nSaving all solutions to %s...\n", csv_file);
      glp_dual_collector_save_csv(dc, csv_file);

      /* Save solutions to binary file */
      printf("Saving all solutions to %s...\n", bin_file);
      glp_dual_collector_save_binary(dc, bin_file);

cleanup:
      /* Cleanup */
      printf("\nCleaning up...\n");
      glp_delete_dual_collector(dc);
      glp_delete_prob(P);

      printf("Done!\n");
      return 0;
}

/* eof */
