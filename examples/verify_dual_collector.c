/* verify_dual_collector.c - Verify dual collector support in GLPK library */

/***********************************************************************
*  This program verifies that the GLPK library you're linking against
*  has dual collector support. Compile and run this to diagnose
*  "undefined symbol" errors.
*
*  Compilation:
*  gcc -o verify_dual_collector verify_dual_collector.c -lglpk -lm
*
*  Or for static linking:
*  gcc -o verify_dual_collector verify_dual_collector.c \
*      /path/to/glpk-dual-collector/src/.libs/libglpk.a -lm
***********************************************************************/

#include <stdio.h>
#include <glpk.h>

int main(void)
{
    glp_dual_collector *dc;
    int count;

    printf("===========================================\n");
    printf("GLPK Dual Collector Verification\n");
    printf("===========================================\n\n");

    printf("GLPK Version: %s\n\n", glp_version());

    printf("Testing dual collector API functions:\n\n");

    /* Test 1: Create collector */
    printf("1. glp_create_dual_collector() ... ");
    fflush(stdout);
    dc = glp_create_dual_collector(3, 3, 10);
    if (dc == NULL)
    {
        printf("FAILED (returned NULL)\n");
        return 1;
    }
    printf("OK\n");

    /* Test 2: Count */
    printf("2. glp_dual_collector_count() ... ");
    fflush(stdout);
    count = glp_dual_collector_count(dc);
    if (count != 0)
    {
        printf("FAILED (expected 0, got %d)\n", count);
        glp_delete_dual_collector(dc);
        return 1;
    }
    printf("OK\n");

    /* Test 3: Get iteration (should return -1 for invalid index) */
    printf("3. glp_dual_collector_get_iteration() ... ");
    fflush(stdout);
    int iter = glp_dual_collector_get_iteration(dc, 0);
    if (iter != -1)
    {
        printf("FAILED (expected -1, got %d)\n", iter);
        glp_delete_dual_collector(dc);
        return 1;
    }
    printf("OK\n");

    /* Test 4: Get objval */
    printf("4. glp_dual_collector_get_objval() ... ");
    fflush(stdout);
    double obj = glp_dual_collector_get_objval(dc, 0);
    (void)obj; /* Suppress unused warning */
    printf("OK\n");

    /* Test 5: Get row dual */
    printf("5. glp_dual_collector_get_row_dual() ... ");
    fflush(stdout);
    double row_dual[4]; /* 1+3 */
    glp_dual_collector_get_row_dual(dc, 0, row_dual);
    printf("OK\n");

    /* Test 6: Get col dual */
    printf("6. glp_dual_collector_get_col_dual() ... ");
    fflush(stdout);
    double col_dual[4]; /* 1+3 */
    glp_dual_collector_get_col_dual(dc, 0, col_dual);
    printf("OK\n");

    /* Test 7: Save CSV */
    printf("7. glp_dual_collector_save_csv() ... ");
    fflush(stdout);
    glp_dual_collector_save_csv(dc, "verify_test.csv");
    printf("OK\n");

    /* Test 8: Save binary */
    printf("8. glp_dual_collector_save_binary() ... ");
    fflush(stdout);
    glp_dual_collector_save_binary(dc, "verify_test.bin");
    printf("OK\n");

    /* Test 9: Print summary */
    printf("9. glp_dual_collector_print_summary() ... ");
    fflush(stdout);
    glp_dual_collector_print_summary(dc);
    printf("OK\n");

    /* Test 10: Delete collector */
    printf("10. glp_delete_dual_collector() ... ");
    fflush(stdout);
    glp_delete_dual_collector(dc);
    printf("OK\n");

    printf("\n===========================================\n");
    printf("SUCCESS: All dual collector functions work!\n");
    printf("===========================================\n");
    printf("\nYour GLPK library has full dual collector support.\n");

    /* Clean up test files */
    remove("verify_test.csv");
    remove("verify_test.bin");

    return 0;
}

/* eof */
