// Eigenvalues and eigenvectors of small symmetric matrices: Householder reduction
// to a tridiagonal matrix, then the QL algorithm with implicit shifts. Class and
// function names are provisional; with these local names the compiler lays out
// the stack as the original does.
#include <math.h>
#include "engine.h"

class EEigenSolver {
public:
    EEigenSolver(int size);
    ~EEigenSolver();

    void SetMatrix(float **mat);

    void Solve2();
    void Solve3();
    void Solve4();
    void SolveN();
    void Solve();
    void SolveDecreasing2();
    void SolveDecreasing3();
    void SolveDecreasing4();
    void SolveDecreasingN();
    void SolveDecreasing();
    void SolveIncreasing2();
    void SolveIncreasing3();
    void SolveIncreasing4();
    void SolveIncreasingN();
    void SolveIncreasing();

    float GetEigenvalue(int i) { return m_diag[i]; }
    float GetEigenvector(int row, int col) { return m_mat[row][col]; }
    float &Matrix(int row, int col) { return m_mat[row][col]; }

private:
    static void Tridiagonal2(float **mat, float *diag, float *subd);
    static void Tridiagonal3(float **mat, float *diag, float *subd);
    static void Tridiagonal4(float **mat, float *diag, float *subd);
    static void TridiagonalN(int size, float **mat, float *diag, float *subd);
    static bool QLAlgorithm(int size, float *diag, float *subd, float **mat);
    static void DecreasingSort(int size, float *eigval, float **eigvec);
    static void IncreasingSort(int size, float *eigval, float **eigvec);

    int m_size;                     // 0x00
    float **m_mat;                  // 0x04, the input matrix, then the eigenvectors
    float *m_diag;                  // 0x08, then the eigenvalues
    float *m_subd;                  // 0x0c
    float m_storage[4][4];          // 0x10
    float *m_rows[4];               // 0x50
    float m_diagStorage[4];         // 0x60
    float m_subdStorage[4];         // 0x70
};

EEigenSolver::EEigenSolver(int size) // 0x00697e60
{
    m_size = size;
    m_mat = m_rows;
    for (int i = 0; i < m_size; i++)
        m_mat[i] = m_storage[i];
    m_diag = m_diagStorage;
    m_subd = m_subdStorage;
}

EEigenSolver::~EEigenSolver() // 0x00697ee0
{
}

void EEigenSolver::Tridiagonal2(float **mat, float *diag, float *subd) // 0x00697ef0
{
    // already tridiagonal
    diag[0] = mat[0][0];
    diag[1] = mat[1][1];
    subd[0] = mat[0][1];
    subd[1] = 0.0f;
    mat[0][0] = 1.0f;
    mat[0][1] = 0.0f;
    mat[1][0] = 0.0f;
    mat[1][1] = 1.0f;
}

void EEigenSolver::Tridiagonal3(float **mat, float *diag, float *subd) // 0x00697f50
{
    float fM00 = mat[0][0];
    float fM01 = mat[0][1];
    float fM02 = mat[0][2];
    float fM11 = mat[1][1];
    float fM12 = mat[1][2];
    float fM22 = mat[2][2];

    diag[0] = fM00;
    subd[2] = 0.0f;
    if (fM02 != 0.0) {
        float fLength = sqrtf(fM01 * fM01 + fM02 * fM02);
        float fInvLength = 1.0 / fLength;
        fM01 *= fInvLength;
        fM02 *= fInvLength;
        float fQ = 2.0 * fM01 * fM12 + fM02 * (fM22 - fM11);
        diag[1] = fM11 + fM02 * fQ;
        diag[2] = fM22 - fM02 * fQ;
        subd[0] = fLength;
        subd[1] = fM12 - fM01 * fQ;
        mat[0][0] = 1.0f;
        mat[0][1] = 0.0f;
        mat[0][2] = 0.0f;
        mat[1][0] = 0.0f;
        mat[1][1] = fM01;
        mat[1][2] = fM02;
        mat[2][0] = 0.0f;
        mat[2][1] = fM02;
        mat[2][2] = -fM01;
    } else {
        diag[1] = fM11;
        diag[2] = fM22;
        subd[0] = fM01;
        subd[1] = fM12;
        mat[0][0] = 1.0f;
        mat[0][1] = 0.0f;
        mat[0][2] = 0.0f;
        mat[1][0] = 0.0f;
        mat[1][1] = 1.0f;
        mat[1][2] = 0.0f;
        mat[2][0] = 0.0f;
        mat[2][1] = 0.0f;
        mat[2][2] = 1.0f;
    }
}

void EEigenSolver::Tridiagonal4(float **mat, float *diag, float *subd) // 0x00698140
{
    float fM00 = mat[0][0];
    float fM01 = mat[0][1];
    float fM02 = mat[0][2];
    float fM03 = mat[0][3];
    float fM11 = mat[1][1];
    float fM12 = mat[1][2];
    float fM13 = mat[1][3];
    float fM22 = mat[2][2];
    float fM23 = mat[2][3];
    float fM33 = mat[3][3];

    diag[0] = fM00;
    subd[3] = 0.0f;
    mat[0][0] = 1.0f;
    mat[0][1] = 0.0f;
    mat[0][2] = 0.0f;
    mat[0][3] = 0.0f;
    mat[1][0] = 0.0f;
    mat[2][0] = 0.0f;
    mat[3][0] = 0.0f;

    float fLength, fInvLength;
    if (fM02 != 0.0 || fM03 != 0.0) {
        float fQ11, fQ12, fQ13, fQ21, fQ22, fQ23, fQ31, fQ32, fQ33;
        float fV0, fV1, fV2;

        // first column of Q
        fLength = sqrtf(fM01 * fM01 + fM02 * fM02 + fM03 * fM03);
        fInvLength = 1.0 / fLength;
        fQ11 = fM01 * fInvLength;
        fQ21 = fM02 * fInvLength;
        fQ31 = fM03 * fInvLength;
        subd[0] = fLength;

        // S * Q1
        fV0 = fM11 * fQ11 + fM12 * fQ21 + fM13 * fQ31;
        fV1 = fM12 * fQ11 + fM22 * fQ21 + fM23 * fQ31;
        fV2 = fM13 * fQ11 + fM23 * fQ21 + fM33 * fQ31;
        diag[1] = fQ11 * fV0 + fQ21 * fV1 + fQ31 * fV2;

        // third column, Q1 x (S * Q1)
        fQ13 = fQ21 * fV2 - fQ31 * fV1;
        fQ23 = fQ31 * fV0 - fQ11 * fV2;
        fQ33 = fQ11 * fV1 - fQ21 * fV0;
        fLength = sqrtf(fQ13 * fQ13 + fQ23 * fQ23 + fQ33 * fQ33);
        if (fLength > 0.0) {
            fInvLength = 1.0 / fLength;
            fQ13 *= fInvLength;
            fQ23 *= fInvLength;
            fQ33 *= fInvLength;

            // second column, Q3 x Q1
            fQ12 = fQ23 * fQ31 - fQ33 * fQ21;
            fQ22 = fQ33 * fQ11 - fQ13 * fQ31;
            fQ32 = fQ13 * fQ21 - fQ23 * fQ11;

            fV0 = fQ12 * fM11 + fQ22 * fM12 + fQ32 * fM13;
            fV1 = fQ12 * fM12 + fQ22 * fM22 + fQ32 * fM23;
            fV2 = fQ12 * fM13 + fQ22 * fM23 + fQ32 * fM33;
            subd[1] = fQ11 * fV0 + fQ21 * fV1 + fQ31 * fV2;
            diag[2] = fQ12 * fV0 + fQ22 * fV1 + fQ32 * fV2;
            subd[2] = fQ13 * fV0 + fQ23 * fV1 + fQ33 * fV2;

            fV0 = fQ13 * fM11 + fQ23 * fM12 + fQ33 * fM13;
            fV1 = fQ13 * fM12 + fQ23 * fM22 + fQ33 * fM23;
            fV2 = fQ13 * fM13 + fQ23 * fM23 + fQ33 * fM33;
            diag[3] = fQ13 * fV0 + fQ23 * fV1 + fQ33 * fV2;
        } else {
            // S * Q1 is parallel to Q1: any two orthogonal columns will do
            subd[1] = 0.0f;
            fLength = fQ21 * fQ21 + fQ31 * fQ31;
            if (fLength > 0.0) {
                fInvLength = 1.0 / fLength;
                float fTmp = fQ11 - 1.0;
                fQ12 = -fQ21;
                fQ22 = 1.0 + fTmp * fQ21 * fQ21 * fInvLength;
                fQ32 = fTmp * fQ21 * fQ31 * fInvLength;
                fQ13 = -fQ31;
                fQ23 = fQ32;
                fQ33 = 1.0 + fTmp * fQ31 * fQ31 * fInvLength;

                fV0 = fQ12 * fM11 + fQ22 * fM12 + fQ32 * fM13;
                fV1 = fQ12 * fM12 + fQ22 * fM22 + fQ32 * fM23;
                fV2 = fQ12 * fM13 + fQ22 * fM23 + fQ32 * fM33;
                diag[2] = fQ12 * fV0 + fQ22 * fV1 + fQ32 * fV2;
                subd[2] = fQ13 * fV0 + fQ23 * fV1 + fQ33 * fV2;

                fV0 = fQ13 * fM11 + fQ23 * fM12 + fQ33 * fM13;
                fV1 = fQ13 * fM12 + fQ23 * fM22 + fQ33 * fM23;
                fV2 = fQ13 * fM13 + fQ23 * fM23 + fQ33 * fM33;
                diag[3] = fQ13 * fV0 + fQ23 * fV1 + fQ33 * fV2;
            } else {
                fQ12 = 0.0f;
                fQ22 = 1.0f;
                fQ32 = 0.0f;
                fQ13 = 0.0f;
                fQ23 = 0.0f;
                fQ33 = 1.0f;
                diag[2] = fM22;
                diag[3] = fM33;
                subd[2] = fM23;
            }
        }

        mat[1][1] = fQ11;
        mat[1][2] = fQ12;
        mat[1][3] = fQ13;
        mat[2][1] = fQ21;
        mat[2][2] = fQ22;
        mat[2][3] = fQ23;
        mat[3][1] = fQ31;
        mat[3][2] = fQ32;
        mat[3][3] = fQ33;
    } else {
        diag[1] = fM11;
        subd[0] = fM01;
        mat[1][1] = 1.0f;
        mat[2][1] = 0.0f;
        mat[3][1] = 0.0f;
        if (fM13 != 0.0) {
            fLength = sqrtf(fM12 * fM12 + fM13 * fM13);
            fInvLength = 1.0 / fLength;
            fM12 *= fInvLength;
            fM13 *= fInvLength;
            float fQ = 2.0 * fM12 * fM23 + fM13 * (fM33 - fM22);
            diag[2] = fM22 + fM13 * fQ;
            diag[3] = fM33 - fM13 * fQ;
            subd[1] = fLength;
            subd[2] = fM23 - fM12 * fQ;
            mat[1][2] = 0.0f;
            mat[1][3] = 0.0f;
            mat[2][2] = fM12;
            mat[2][3] = fM13;
            mat[3][2] = fM13;
            mat[3][3] = -fM12;
        } else {
            diag[2] = fM22;
            diag[3] = fM33;
            subd[1] = fM12;
            subd[2] = fM23;
            mat[1][2] = 0.0f;
            mat[1][3] = 0.0f;
            mat[2][2] = 1.0f;
            mat[2][3] = 0.0f;
            mat[3][2] = 0.0f;
            mat[3][3] = 1.0f;
        }
    }
}

// Empty in the original: sizes above 4 are not supported.
void EEigenSolver::TridiagonalN(int, float **, float *, float *) // 0x00698880
{
}

bool EEigenSolver::QLAlgorithm(int size, float *diag, float *subd, float **mat) // 0x00698890
{
    const int iMaxIter = 32;

    for (int i0 = 0; i0 < size; i0++) {
        int i1;
        for (i1 = 0; i1 < iMaxIter; i1++) {
            int i2;
            for (i2 = i0; i2 <= size - 2; i2++) {
                float fTmp = fabsf(diag[i2]) + fabsf(diag[i2 + 1]);
                if (fabsf(subd[i2]) + fTmp == fTmp)
                    break;
            }
            if (i2 == i0)
                break;

            float fG = (diag[i0 + 1] - diag[i0]) / (2.0 * subd[i0]);
            float fR = sqrtf(fG * fG + 1.0);
            if (fG < 0.0)
                fG = diag[i2] - diag[i0] + subd[i0] / (fG - fR);
            else
                fG = diag[i2] - diag[i0] + subd[i0] / (fG + fR);
            float fSin = 1.0f;
            float fCos = 1.0f;
            float fP = 0.0f;
            for (int i3 = i2 - 1; i3 >= i0; i3--) {
                float fF = fSin * subd[i3];
                float fB = fCos * subd[i3];
                if (fabsf(fF) >= fabsf(fG)) {
                    fCos = fG / fF;
                    fR = sqrtf(fCos * fCos + 1.0);
                    subd[i3 + 1] = fF * fR;
                    fSin = 1.0 / fR;
                    fCos *= fSin;
                } else {
                    fSin = fF / fG;
                    fR = sqrtf(fSin * fSin + 1.0);
                    subd[i3 + 1] = fG * fR;
                    fCos = 1.0 / fR;
                    fSin *= fCos;
                }
                fG = diag[i3 + 1] - fP;
                fR = (diag[i3] - fG) * fSin + 2.0 * fB * fCos;
                fP = fSin * fR;
                diag[i3 + 1] = fG + fP;
                fG = fCos * fR - fB;

                for (int i4 = 0; i4 < size; i4++) {
                    fF = mat[i4][i3 + 1];
                    mat[i4][i3 + 1] = fSin * mat[i4][i3] + fCos * fF;
                    mat[i4][i3] = fCos * mat[i4][i3] - fSin * fF;
                }
            }
            diag[i0] -= fP;
            subd[i0] = fG;
            subd[i2] = 0.0f;
        }
        if (i1 == iMaxIter)
            return false;
    }
    return true;
}

void EEigenSolver::DecreasingSort(int size, float *eigval, float **eigvec) // 0x00698c40
{
    // selection sort, largest first
    for (int i0 = 0, i1; i0 <= size - 2; i0++) {
        i1 = i0;
        float fMax = eigval[i1];
        int i2;
        for (i2 = i0 + 1; i2 < size; i2++) {
            if (eigval[i2] > fMax) {
                i1 = i2;
                fMax = eigval[i1];
            }
        }
        if (i1 != i0) {
            eigval[i1] = eigval[i0];
            eigval[i0] = fMax;
            for (i2 = 0; i2 < size; i2++) {
                float fTmp = eigvec[i2][i0];
                eigvec[i2][i0] = eigvec[i2][i1];
                eigvec[i2][i1] = fTmp;
            }
        }
    }
}

void EEigenSolver::IncreasingSort(int size, float *eigval, float **eigvec) // 0x00698d50
{
    // selection sort, smallest first
    for (int i0 = 0, i1; i0 <= size - 2; i0++) {
        i1 = i0;
        float fMin = eigval[i1];
        int i2;
        for (i2 = i0 + 1; i2 < size; i2++) {
            if (eigval[i2] < fMin) {
                i1 = i2;
                fMin = eigval[i1];
            }
        }
        if (i1 != i0) {
            eigval[i1] = eigval[i0];
            eigval[i0] = fMin;
            for (i2 = 0; i2 < size; i2++) {
                float fTmp = eigvec[i2][i0];
                eigvec[i2][i0] = eigvec[i2][i1];
                eigvec[i2][i1] = fTmp;
            }
        }
    }
}

void EEigenSolver::SetMatrix(float **mat) // 0x00698e60
{
    for (int i = 0; i < m_size; i++) {
        for (int j = 0; j < m_size; j++)
            m_mat[i][j] = mat[i][j];
    }
}

void EEigenSolver::Solve2() // 0x00698ed0
{
    Tridiagonal2(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
}

void EEigenSolver::Solve3() // 0x00698f20
{
    Tridiagonal3(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
}

void EEigenSolver::Solve4() // 0x00698f70
{
    Tridiagonal4(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
}

void EEigenSolver::SolveN() // 0x00698fc0
{
    TridiagonalN(m_size, m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
}

void EEigenSolver::Solve() // 0x00699020
{
    switch (m_size) {
    case 2:
        Tridiagonal2(m_mat, m_diag, m_subd);
        break;
    case 3:
        Tridiagonal3(m_mat, m_diag, m_subd);
        break;
    case 4:
        Tridiagonal4(m_mat, m_diag, m_subd);
        break;
    default:
        TridiagonalN(m_size, m_mat, m_diag, m_subd);
        break;
    }
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
}

void EEigenSolver::SolveDecreasing2() // 0x006990f0
{
    Tridiagonal2(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    DecreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveDecreasing3() // 0x00699160
{
    Tridiagonal3(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    DecreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveDecreasing4() // 0x006991d0
{
    Tridiagonal4(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    DecreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveDecreasingN() // 0x00699240
{
    TridiagonalN(m_size, m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    DecreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveDecreasing() // 0x006992b0
{
    switch (m_size) {
    case 2:
        Tridiagonal2(m_mat, m_diag, m_subd);
        break;
    case 3:
        Tridiagonal3(m_mat, m_diag, m_subd);
        break;
    case 4:
        Tridiagonal4(m_mat, m_diag, m_subd);
        break;
    default:
        TridiagonalN(m_size, m_mat, m_diag, m_subd);
        break;
    }
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    DecreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveIncreasing2() // 0x006993a0
{
    Tridiagonal2(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    IncreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveIncreasing3() // 0x00699410
{
    Tridiagonal3(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    IncreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveIncreasing4() // 0x00699480
{
    Tridiagonal4(m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    IncreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveIncreasingN() // 0x006994f0
{
    TridiagonalN(m_size, m_mat, m_diag, m_subd);
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    IncreasingSort(m_size, m_diag, m_mat);
}

void EEigenSolver::SolveIncreasing() // 0x00699560
{
    switch (m_size) {
    case 2:
        Tridiagonal2(m_mat, m_diag, m_subd);
        break;
    case 3:
        Tridiagonal3(m_mat, m_diag, m_subd);
        break;
    case 4:
        Tridiagonal4(m_mat, m_diag, m_subd);
        break;
    default:
        TridiagonalN(m_size, m_mat, m_diag, m_subd);
        break;
    }
    QLAlgorithm(m_size, m_diag, m_subd, m_mat);
    IncreasingSort(m_size, m_diag, m_mat);
}

// Row-major square matrices; the eigenvalues of the positive semidefinite
// matrices they are used with are clamped at 0.
struct EEigenMatrix2 {
    void GetEigen(float *values, EEigenMatrix2 &vectors);
    float *operator[](int row) { return m[row]; }
    float m[2][2];
};

void EEigenMatrix2::GetEigen(float *values, EEigenMatrix2 &vectors) // 0x00699650
{
    EEigenSolver solver(2);
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++)
            solver.Matrix(j, i) = (*this)[i][j];
    }
    solver.SolveDecreasing();
    for (int k = 0; k < 2; k++) {
        values[k] = Max(0.0f, solver.GetEigenvalue(k));
        for (int l = 0; l < 2; l++)
            vectors[k][l] = solver.GetEigenvector(l, k);
    }
}

struct EEigenMatrix3 {
    void GetEigen(float *values, EEigenMatrix3 &vectors);
    float *operator[](int row) { return m[row]; }
    float m[3][3];
};

void EEigenMatrix3::GetEigen(float *values, EEigenMatrix3 &vectors) // 0x006997d0
{
    EEigenSolver solver(3);
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++)
            solver.Matrix(j, i) = (*this)[i][j];
    }
    solver.SolveDecreasing();
    for (int k = 0; k < 3; k++) {
        values[k] = Max(0.0f, solver.GetEigenvalue(k));
        for (int l = 0; l < 3; l++)
            vectors[k][l] = solver.GetEigenvector(l, k);
    }
}

struct EEigenMatrix4 {
    void GetEigen(float *values, EEigenMatrix4 &vectors);
    float *operator[](int row) { return m[row]; }
    float m[4][4];
};

void EEigenMatrix4::GetEigen(float *values, EEigenMatrix4 &vectors) // 0x00699950
{
    EEigenSolver solver(4);
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            solver.Matrix(j, i) = (*this)[i][j];
    }
    solver.SolveDecreasing();
    for (int k = 0; k < 4; k++) {
        values[k] = Max(0.0f, solver.GetEigenvalue(k));
        for (int l = 0; l < 4; l++)
            vectors[k][l] = solver.GetEigenvector(l, k);
    }
}
