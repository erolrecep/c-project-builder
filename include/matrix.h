#ifndef MATRIX_H
#define MATRIX_H
typedef struct matrix{
    int rows, cols;
    double **data;
} matrix;

typedef struct LUP{
    matrix *L;
    matrix *U;
    int *P;
    int n;
} LUP;

matrix make_identity_homography();
matrix make_translation_homography(float dx, float dy);

void free_matrix(matrix m);
matrix make_matrix(int rows, int cols);
matrix copy_matrix(matrix m);
matrix augment_matrix(matrix m);
matrix make_identity(int rows, int cols);
matrix matrix_mult_matrix(matrix a, matrix b);
matrix matrix_sub_matrix(matrix a, matrix b);
matrix transpose_matrix(matrix m);
void scale_matrix(matrix m, double s);
double *matrix_mult_vector(matrix m, double *v);
void print_matrix(matrix m);
double *LUP_solve(matrix L, matrix U, int *p, double *b);
matrix matrix_invert(matrix m);
int* in_place_LUP(matrix m);
matrix random_matrix(int rows, int cols);
double **n_principal_components(matrix m, int n);
double *sle_solve(matrix A, double *b);
matrix solve_system(matrix M, matrix b);
void test_matrix();

#endif
