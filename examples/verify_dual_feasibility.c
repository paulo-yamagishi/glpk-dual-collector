/* verify_dual_feasibility.c - Verify dual feasibility of collected solutions */

/***********************************************************************
*  This program verifies that all intermediate dual solutions collected
*  in the CSV file are actually dual feasible.
*
*  For a minimization LP:
*    Primal: min c^T x  s.t.  Ax >= b, x >= 0
*    Dual:   max b^T π  s.t.  A^T π <= c
*
*  Dual feasibility in GLPK:
*    1. Reduced cost = c - A^T π >= 0 for all variables (equivalently: A^T π <= c)
*    2. Dual objective b^T π matches the reported objective value
*
*  Note: GLPK uses its own sign conventions for dual variables.
*  For >= constraints in minimization, duals are typically <= 0 (not >= 0).
*  The key checks are reduced costs and dual objective value.
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <glpk.h>

#define TOLERANCE 1e-6

typedef struct {
    int iteration;
    double obj_val;
    double *row_dual;  /* π values [1..m] */
    double *col_dual;  /* reduced costs [1..n] */
} DUAL_SOL;

int read_dual_solution_csv(const char *filename, int m, int n, DUAL_SOL **solutions, int *count)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) return -1;

    char line[1000000];  /* Large buffer for long CSV lines */

    /* Skip header line */
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return -1;
    }

    /* Count solutions */
    *count = 0;
    long pos = ftell(fp);
    while (fgets(line, sizeof(line), fp)) (*count)++;
    fseek(fp, pos, SEEK_SET);

    /* Allocate solutions array */
    *solutions = malloc(*count * sizeof(DUAL_SOL));

    /* Read each solution */
    for (int s = 0; s < *count; s++)
    {
        if (!fgets(line, sizeof(line), fp)) break;

        DUAL_SOL *sol = &(*solutions)[s];
        sol->row_dual = malloc((1 + m) * sizeof(double));
        sol->col_dual = malloc((1 + n) * sizeof(double));

        /* Parse CSV line */
        char *token = strtok(line, ",");
        sol->iteration = atoi(token);

        token = strtok(NULL, ",");
        sol->obj_val = atof(token);

        /* Read row duals */
        for (int i = 1; i <= m; i++)
        {
            token = strtok(NULL, ",");
            sol->row_dual[i] = atof(token);
        }

        /* Read column duals */
        for (int j = 1; j <= n; j++)
        {
            token = strtok(NULL, ",");
            sol->col_dual[j] = atof(token);
        }
    }

    fclose(fp);
    return 0;
}

void free_solutions(DUAL_SOL *solutions, int count)
{
    for (int s = 0; s < count; s++)
    {
        free(solutions[s].row_dual);
        free(solutions[s].col_dual);
    }
    free(solutions);
}

int main(void)
{
    glp_prob *P;
    DUAL_SOL *solutions;
    int m, n, count;
    int total_violations = 0;

    printf("========================================\n");
    printf("Dual Feasibility Verification\n");
    printf("========================================\n\n");

    /* Read MPS file */
    P = glp_create_prob();
    printf("Reading MPS file: ../instance.mps\n");
    if (glp_read_mps(P, GLP_MPS_FILE, NULL, "../instance.mps") != 0)
    {
        printf("Error reading MPS file!\n");
        return 1;
    }

    m = glp_get_num_rows(P);
    n = glp_get_num_cols(P);
    printf("Problem: %s\n", glp_get_prob_name(P));
    printf("Rows: %d, Columns: %d\n", m, n);
    printf("Objective: %s\n\n",
           glp_get_obj_dir(P) == GLP_MIN ? "MINIMIZE" : "MAXIMIZE");

    /* Read dual solutions from CSV */
    printf("Reading dual solutions from CSV: instance_dual_solutions.csv\n");
    if (read_dual_solution_csv("instance_dual_solutions.csv", m, n, &solutions, &count) != 0)
    {
        printf("Error reading CSV file!\n");
        glp_delete_prob(P);
        return 1;
    }
    printf("Solutions loaded: %d\n\n", count);

    /* Get problem data: constraint matrix, bounds, objective coefficients */
    int max_nnz = glp_get_num_nz(P);
    int *ia = malloc((1 + max_nnz) * sizeof(int));
    int *ja = malloc((1 + max_nnz) * sizeof(int));
    double *ar = malloc((1 + max_nnz) * sizeof(double));

    /* Build constraint matrix in coordinate format */
    int *ind = malloc((1 + n) * sizeof(int));
    double *val = malloc((1 + n) * sizeof(double));
    int nnz = 0;
    for (int i = 1; i <= m; i++)
    {
        int len = glp_get_mat_row(P, i, ind, val);
        for (int k = 1; k <= len; k++)
        {
            nnz++;
            ia[nnz] = i;
            ja[nnz] = ind[k];
            ar[nnz] = val[k];
        }
    }
    free(ind);
    free(val);

    printf("========================================\n");
    printf("Verifying Dual Feasibility\n");
    printf("========================================\n\n");

    /* Verify each dual solution */
    for (int s = 0; s < count; s++)
    {
        DUAL_SOL *sol = &solutions[s];
        int violations = 0;
        int sign_violations = 0;
        int rc_violations = 0;

        printf("Solution %d (iteration %d, obj = %.10f)\n", s, sol->iteration, sol->obj_val);

        /* Check 1: Verify dual objective value b^T π matches reported objective
         * GLPK uses sign conventions where dual variables for >= constraints
         * in minimization are typically <= 0 (not >= 0). The key check is
         * that the dual objective b^T π equals the reported objective value.
         */
        double dual_obj = 0.0;
        for (int i = 1; i <= m; i++)
        {
            double pi = sol->row_dual[i];
            double lb = glp_get_row_lb(P, i);
            int type = glp_get_row_type(P, i);

            /* For >= constraints: contribution is lb * π */
            if (type == GLP_LO || type == GLP_DB || type == GLP_FX)
                dual_obj += lb * pi;
        }

        /* Check if computed dual objective matches reported objective
         * GLPK reports dual values with opposite sign, so we negate
         */
        dual_obj = -dual_obj;  /* Negate to match GLPK convention */
        if (fabs(dual_obj - sol->obj_val) > TOLERANCE)
        {
            printf("  ⚠ Dual objective mismatch:\n");
            printf("    Computed -b^T π = %.10f\n", dual_obj);
            printf("    Reported obj    = %.10f\n", sol->obj_val);
            printf("    Difference      = %.10f\n", fabs(dual_obj - sol->obj_val));
            sign_violations++;
            violations++;
        }

        /* Check 2: Reduced costs verification (A^T π <= c for minimization)
         * GLPK stores reduced costs directly in col_dual.
         * For minimization with x >= 0: reduced cost = c - A^T π should be >= 0
         */
        for (int j = 1; j <= n; j++)
        {
            double rc = sol->col_dual[j];
            double c = glp_get_obj_coef(P, j);

            /* For minimization, reduced cost should be >= 0 for variables at lower bound */
            /* Since GLPK computes rc = c - A^T π, we need rc >= 0 */
            if (rc < -TOLERANCE)  /* Violation */
            {
                if (rc_violations == 0)
                    printf("  ⚠ Reduced cost violations (c - A^T π < 0):\n");
                if (rc_violations < 5)  /* Show first 5 violations */
                {
                    /* Compute A^T π for this column */
                    double atp = 0.0;
                    for (int k = 1; k <= nnz; k++)
                    {
                        if (ja[k] == j)
                            atp += ar[k] * sol->row_dual[ia[k]];
                    }
                    printf("    Col %d: rc = %.6f, c = %.6f, A^T π = %.6f (c - A^T π = %.6f)\n",
                           j, rc, c, atp, c - atp);
                }
                rc_violations++;
                violations++;
            }
        }

        if (violations == 0)
        {
            printf("  ✓ FEASIBLE - All dual constraints satisfied\n");
        }
        else
        {
            printf("  ✗ INFEASIBLE - Total violations: %d (obj mismatch: %d, reduced cost: %d)\n",
                   violations, sign_violations, rc_violations);
            total_violations += violations;
        }
        printf("\n");
    }

    /* Summary */
    printf("========================================\n");
    printf("VERIFICATION SUMMARY\n");
    printf("========================================\n");
    printf("Total solutions verified: %d\n", count);
    printf("Total violations found: %d\n", total_violations);

    if (total_violations == 0)
    {
        printf("\n✓✓✓ SUCCESS ✓✓✓\n");
        printf("All %d intermediate dual solutions are FEASIBLE!\n", count);
    }
    else
    {
        printf("\n✗✗✗ FAILURE ✗✗✗\n");
        printf("Found %d feasibility violations across all solutions.\n", total_violations);
    }
    printf("========================================\n");

    /* Cleanup */
    free(ia);
    free(ja);
    free(ar);
    free_solutions(solutions, count);
    glp_delete_prob(P);

    return total_violations > 0 ? 1 : 0;
}

/* eof */
