/*****************************************************/
/*    This program generates matrix input files      */
/*                  in binary form                   */
/*****************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef SIZE
#define SIZE 1024
#endif
#ifndef MATRIX_TYPE
#define MATRIX_TYPE int
#endif

// The values share one block because main writes a whole matrix with a single fwrite
MATRIX_TYPE **create_matrix(int n)
{
    MATRIX_TYPE **matrix = (MATRIX_TYPE **)malloc(n * sizeof(MATRIX_TYPE *));
    MATRIX_TYPE *values = (MATRIX_TYPE *)malloc((size_t)n * n * sizeof(MATRIX_TYPE));
    if (!matrix || !values)
    {
        fprintf(stderr, "Error: Not enough memory for a %dx%d matrix.\n", n, n);
        exit(1);
    }
    for (int i = 0; i < n; i++)
    {
        matrix[i] = values + (size_t)i * n;
    }
    return matrix;
}

// helper func to generate random values
MATRIX_TYPE generate_random_value()
{
    if ((MATRIX_TYPE)0.5 == 0)
    {
        return (MATRIX_TYPE)(rand() % 1000); // For integers
    }
    else if (sizeof(MATRIX_TYPE) == sizeof(float) || sizeof(MATRIX_TYPE) == sizeof(double))
    {
        return (MATRIX_TYPE)(rand() / (double)RAND_MAX * 1000.0); // For floats/doubles
    }
    return (MATRIX_TYPE)0; // Default case
}

// zeros and ones
void init_ones_matrix(MATRIX_TYPE **matrix, int n)
{
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (i == j)
                matrix[i][j] = 0;
            else
                matrix[i][j] = 1;
        }
    }
}

// random w diagonal zeroes
void init_diag_matrix(MATRIX_TYPE **matrix, int n)
{
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (i == j)
                matrix[i][j] = 0;
            else
                matrix[i][j] = generate_random_value();
        }
    }
}

// all random
void init_matrix(MATRIX_TYPE **matrix, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            matrix[i][j] = generate_random_value();
}

// one matrix after the other, without separators
void write_matrices(FILE *file, const char *name, MATRIX_TYPE **A, MATRIX_TYPE **B, int n)
{
    size_t count = (size_t)n * n;
    int complete = fwrite(A[0], sizeof(MATRIX_TYPE), count, file) == count &&
                   fwrite(B[0], sizeof(MATRIX_TYPE), count, file) == count;
    if (fclose(file) != 0 || !complete)
    {
        fprintf(stderr, "Error: Could not write all values to %s.\n", name);
        exit(1);
    }
}

void free_matrix(MATRIX_TYPE **matrix)
{
    free(matrix[0]);
    free(matrix);
}

int main(int argc, char const *argv[])
{
    srand(time(0));
    int n = SIZE;

    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <rand_matrix_file_name> [diag_matrix_file_name]\n", argv[0]);
        return 1;
    }

    const char *rand_matrix_file_name = argv[1];
    const char *diag_matrix_file_name = (argc >= 3) ? argv[2] : NULL;

    MATRIX_TYPE **A = create_matrix(n);
    MATRIX_TYPE **B = create_matrix(n);

    FILE *random_matrix_file = fopen(rand_matrix_file_name, "wb");
    if (!random_matrix_file)
    {
        fprintf(stderr, "Error: Could not open file %s for writing.\n", rand_matrix_file_name);
        free_matrix(A);
        free_matrix(B);
        return 1;
    }
    init_matrix(A, n);
    init_matrix(B, n);
    write_matrices(random_matrix_file, rand_matrix_file_name, A, B, n);

    if (diag_matrix_file_name != NULL)
    {
        FILE *diag_matrix_file = fopen(diag_matrix_file_name, "wb");
        if (diag_matrix_file != NULL)
        {
            init_diag_matrix(A, n);
            init_diag_matrix(B, n);
            write_matrices(diag_matrix_file, diag_matrix_file_name, A, B, n);
        }
        else
        {
            fprintf(stderr, "Error: Could not open file %s for writing.\n", diag_matrix_file_name);
            return 1;
        }
    }

    free_matrix(A);
    free_matrix(B);

    return 0;
}
