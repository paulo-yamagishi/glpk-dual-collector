/* dual_collect.c - Collect dual solutions from LP problem files */

/***********************************************************************
*  Automatically detects file format (.mps, .lp, .glp) and collects
*  all intermediate dual feasible solutions during dual simplex.
*
*  Usage: dual_collect <filename>
*         where filename is .mps, .lp, or .glp format
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glpk.h>

int main(int argc, char *argv[])
{
    glp_prob *P;
    glp_smcp parm;
    glp_dual_collector *dc;
    const char *filename;
    const char *output_file;
    const char *ext;
    int ret, m, n, count;

    /* Check arguments */
    if (argc < 2 || argc > 3)
    {
        printf("Usage: %s <problem-file> [output-file]\n", argv[0]);
        printf("\nArguments:\n");
        printf("  <problem-file>  Problem file (.mps, .lp, or .glp format)\n");
        printf("  [output-file]   Optional CSV output file (default: dual_solutions.csv)\n");
        printf("\nSupported formats:\n");
        printf("  .mps      - MPS format (fixed or free)\n");
        printf("  .lp       - CPLEX LP format\n");
        printf("  .glp      - GLPK format\n");
        printf("\nExamples:\n");
        printf("  %s problem.mps\n", argv[0]);
        printf("  %s problem.lp my_results.csv\n", argv[0]);
        return 1;
    }

    filename = argv[1];
    output_file = (argc == 3) ? argv[2] : "dual_solutions.csv";

    /* Find file extension */
    ext = strrchr(filename, '.');
    if (ext == NULL)
    {
        printf("Error: Could not determine file format (no extension found)\n");
        printf("Please use .mps, .lp, or .glp extension\n");
        return 1;
    }

    /* Create problem */
    P = glp_create_prob();

    /* Read problem based on file extension */
    printf("Reading problem from %s...\n", filename);

    if (strcmp(ext, ".mps") == 0)
    {
        /* Read MPS format (free format) */
        ret = glp_read_mps(P, GLP_MPS_FILE, NULL, filename);
    }
    else if (strcmp(ext, ".lp") == 0)
    {
        /* Read CPLEX LP format */
        ret = glp_read_lp(P, NULL, filename);
    }
    else if (strcmp(ext, ".glp") == 0)
    {
        /* Read GLPK format */
        ret = glp_read_prob(P, 0, filename);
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

    /* Get number of collected solutions */
    count = glp_dual_collector_count(dc);
    printf("\nCollected %d intermediate dual feasible solutions\n", count);

    /* Save to CSV */
    printf("\nExporting to %s...\n", output_file);
    glp_dual_collector_save_csv(dc, output_file);
    printf("Done! Results saved to %s\n", output_file);

cleanup:
    /* Cleanup */
    glp_delete_dual_collector(dc);
    glp_delete_prob(P);

    return (ret == 0 ? 0 : 1);
}

/* eof */
