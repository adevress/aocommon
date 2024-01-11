#ifndef AOCOMMON_MATRIX_2X2_H_
#define AOCOMMON_MATRIX_2X2_H_

#include "avx/AvxMacros.h"

#ifdef USE_AVX_MATRIX
#include "avx/MatrixComplexFloat2x2.h"
#include "avx/MatrixComplexDouble2x2.h"
#endif
#include "scalar/matrix2x2.h"

namespace aocommon {

#ifdef USE_AVX_MATRIX
using MC2x2 = avx::MatrixComplexDouble2x2;
using MC2x2F = avx::MatrixComplexFloat2x2;
#else
using MC2x2 = scalar::MC2x2Base<double>;
using MC2x2F = scalar::MC2x2Base<float>;
#endif
using Matrix2x2 = scalar::Matrix2x2;
}  // namespace aocommon

#endif
