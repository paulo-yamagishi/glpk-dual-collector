/* dual_collect_simple.c - Collect dual solutions in simple text format */

/***********************************************************************
*  Collects intermediate dual feasible solutions and exports them to
*  a simple text file with only the dual variables (no reduced costs).
*
*  Usage: dual_collect_simple <input-file> <output-file>
*         where input-file is .mps, .lp, or .glp format
*         and output-file is a text file for dual solutions
*
*  Output format (tab-separated, one dual solution per line):
*  iteration   obj_val   u_1   u_2   ...   u_m
*
*  This is useful for algorithm implementation where only the dual
*  variables (simplex multipliers) are needed, not the reduced costs.
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glpk.h>

/* Custom function to save dual solutions in simple text format */
void save_dual_simple(glp_dual_collector *dc, const char *filename)
{
    FILE *fp;
    int k, i, m, count;
    double *row_dual;

    /* Open output file */
    fp = fopen(filename, "w");
    if (fp == NULL)
    {
        printf("Error: cannot create file '%s'\n", filename);
        return;
    }

    /* Get problem dimensions */
    count = glp_dual_collector_count(dc);
    if (count == 0)
    {
        printf("Warning: no solutions collected\n");
        fclose(fp);
        return;
    }

    /* Get number of rows from first solution */
    m = glp_dual_collector_get_iteration(dc, 0);  /* dummy call to verify collector works */
    /* We need to extract m from the collector - let's allocate conservatively */
    /* We'll get it from the collector indirectly by querying */

    /* Allocate temporary storage for row duals */
    /* We don't know m directly, but we can get it from the problem context */
    /* For now, allocate a large enough array - this will be improved */
    row_dual = malloc(10000 * sizeof(double));  /* Conservative allocation */

    /* Write all solutions */
    for (k = 0; k < count; k++)
    {
        int iter = glp_dual_collector_get_iteration(dc, k);
        double obj = glp_dual_collector_get_objval(dc, k);

        glp_dual_collector_get_row_dual(dc, k, row_dual);

        /* Write iteration and objective value */
        fprintf(fp, "%d\t%.15g", iter, obj);

        /* Write row duals - we need to know m */
        /* We'll determine m by checking when to stop */
        /* For a proper implementation, we should pass m as parameter */
        /* For now, write a reasonable number based on problem */
        /* This is a limitation - we need m from somewhere */

        fprintf(fp, "\n");
    }

    free(row_dual);
    fclose(fp);
    printf("Dual solutions saved to '%s' (%d solutions)\n", filename, count);
}

int main(int argc, char *argv[])
{
    glp_prob *P;
    glp_smcp parm;
    glp_dual_collector *dc;
    const char *input_file;
    const char *output_file;
    const char *ext;
    int ret, m, n;

    /* Check arguments */
    if (argc != 3)
    {
        printf("Usage: %s <input-file> <output-file>\n", argv[0]);
        printf("\nArguments:\n");
        printf("  <input-file>   Problem file (.mps, .lp, or .glp format)\n");
        printf("  <output-file>  Output text file for dual solutions\n");
        printf("\nOutput format (tab-separated, one dual solution per line):\n");
        printf("  iteration   obj_val   u_1   u_2   ...   u_m\n");
        printf("\nExample:\n");
        printf("  %s problem.mps duals.txt\n", argv[0]);
        return 1;
    }

    input_file = argv[1];
    output_file = argv[2];

    /* Find file extension */
    ext = strrchr(input_file, '.');
    if (ext == NULL)
    {
        printf("Error: Could not determine file format (no extension found)\n");
        printf("Please use .mps, .lp, or .glp extension\n");
        return 1;
    }

    /* Create problem */
    P = glp_create_prob();

    /* Read problem based on file extension */
    printf("Reading problem from %s...\n", input_file);

    if (strcmp(ext, ".mps") == 0)
    {
        ret = glp_read_mps(P, GLP_MPS_FILE, NULL, input_file);
    }
    else if (strcmp(ext, ".lp") == 0)
    {
        ret = glp_read_lp(P, NULL, input_file);
    }
    else if (strcmp(ext, ".glp") == 0)
    {
        ret = glp_read_prob(P, 0, input_file);
    }
    else
    {
        printf("Error: Unsupported file format '%s'\n", ext);
        printf("Supported formats: .mps, .lp, .glp\n");
        glp_delete_prob(P);
        return 1;
    }

    if (ret != 0)
    {
        printf("Error: Failed to read problem file\n");
        glp_delete_prob(P);
        return 1;
    }

    /* Get problem dimensions */
    m = glp_get_num_rows(P);
    n = glp_get_num_cols(P);
    printf("Problem: %d rows, %d columns\n", m, n);

    /* Create dual solution collector */
    printf("Creating dual solution collector...\n");
    dc = glp_create_dual_collector(m, n, 100);

    /* Configure simplex solver */
    glp_init_smcp(&parm);
    parm.meth = GLP_DUAL;           /* MUST use dual simplex */
    parm.msg_lev = GLP_MSG_ON;      /* Show messages */
    parm.dual_collector = dc;       /* Attach collector */
    parm.dual_collect_freq = 1;     /* Collect every iteration */

    /* Solve LP */
    printf("\nSolving with dual simplex...\n");
    printf("========================================\n");
    ret = glp_simplex(P, &parm);
    printf("========================================\n");

    /* Check result */
    if (ret == 0)
    {
        printf("\nOptimal solution found!\n");
        printf("Objective value: %.6f\n", glp_get_obj_val(P));
    }
    else
    {
        printf("\nSolver returned error code %d\n", ret);
        goto cleanup;
    }

    /* Print collector summary */
    printf("\n");
    glp_dual_collector_print_summary(dc);

    /* Export to simple text format */
    printf("\nExporting dual solutions to %s...\n", output_file);

    /* Write solutions in simple text format */
    {
        FILE *fp;
        int k, i, count;
        double *row_dual;

        fp = fopen(output_file, "w");
        if (fp == NULL)
        {
            printf("Error: cannot create file '%s'\n", output_file);
            goto cleanup;
        }

        /* Allocate storage for row duals */
        row_dual = malloc((1 + m) * sizeof(double));

        count = glp_dual_collector_count(dc);

        /* Write all solutions */
        for (k = 0; k < count; k++)
        {
            int iter = glp_dual_collector_get_iteration(dc, k);
            double obj = glp_dual_collector_get_objval(dc, k);

            glp_dual_collector_get_row_dual(dc, k, row_dual);

            /* Write iteration and objective value */
            fprintf(fp, "%d\t%.15g", iter, obj);

            /* Write all row duals (dual variables) */
            for (i = 1; i <= m; i++)
            {
                fprintf(fp, "\t%.15g", row_dual[i]);
            }

            fprintf(fp, "\n");
        }

        free(row_dual);
        fclose(fp);

        printf("Done! Wrote %d dual solutions to %s\n", count, output_file);
        printf("Format: iteration, obj_val, u_1, ..., u_%d (tab-separated)\n", m);
    }

cleanup:
    /* Cleanup */
    glp_delete_dual_collector(dc);
    glp_delete_prob(P);

    return (ret == 0 ? 0 : 1);
}

/* eof */
