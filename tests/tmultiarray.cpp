#include <boost/test/unit_test.hpp>

#include <complex>
#include <numeric>
#include <string>

#include <aocommon/multiarray.h>

namespace aocommon {

BOOST_AUTO_TEST_SUITE(multi_array)

static_assert(details::MultiArraySize<bool>(1) == 1);
static_assert(details::MultiArraySize<bool>(3) == 3);
static_assert(details::MultiArraySize<int>(1) == sizeof(int));
static_assert(details::MultiArraySize<int>(3) == 3 * sizeof(int));
static_assert(details::MultiArraySize<bool, bool>(3) == 6);
static_assert(details::MultiArraySize<int, bool>(3) == 3 * (1 + sizeof(int)));

static_assert(details::AlignedMultiArraySize<int>(0) == 0);
static_assert(details::AlignedMultiArraySize<int>(1) == sizeof(int));
static_assert(details::AlignedMultiArraySize<int, char>(1) == sizeof(int) * 2);

static_assert(details::HasCorrectAlignmentOrdering<bool>::value);
static_assert(details::HasCorrectAlignmentOrdering<int, char>::value);
static_assert(details::HasCorrectAlignmentOrdering<double, int32_t, char>::value);
static_assert(!details::HasCorrectAlignmentOrdering<char, double>::value);
static_assert(!details::HasCorrectAlignmentOrdering<double, char, double>::value);

BOOST_AUTO_TEST_CASE(empty_construct) {
  BOOST_CHECK(!MultiArray<bool>());
  BOOST_CHECK(!MultiArray<std::string>());
  BOOST_CHECK(!MultiArray<double>());
}

BOOST_AUTO_TEST_CASE(single) {
  MultiArray<bool> bool_array(3, false);
  bool* values = bool_array.Get<0>();
  BOOST_CHECK(values);
  values[0] = true;
  values[1] = false;
  values[2] = true;
  BOOST_CHECK(values[0]);
  BOOST_CHECK(!values[1]);
  BOOST_CHECK(values[2]);
  BOOST_CHECK_EQUAL(bool_array.ByteLength(), 3);
  BOOST_CHECK_EQUAL(bool_array.Size(), 3);
  BOOST_CHECK_EQUAL(bool_array.Span<0>().size(), 3);
  BOOST_CHECK(bool_array.Span<0>()[0]);
  BOOST_CHECK(!bool_array.Span<0>()[1]);
  BOOST_CHECK(bool_array.Span<0>()[2]);
}

BOOST_AUTO_TEST_CASE(two_same_types) {
  MultiArray<bool, bool> multi_array(3, false);
  bool* a = multi_array.Get<0>();
  bool* b = multi_array.Get<1>();
  BOOST_CHECK(a);
  BOOST_CHECK(b);
  BOOST_CHECK(a != b);
  a[0] = true;
  a[1] = false;
  a[2] = true;
  b[0] = false;
  b[1] = true;
  b[2] = false;
  BOOST_CHECK(a[0]);
  BOOST_CHECK(!a[1]);
  BOOST_CHECK(a[2]);
  BOOST_CHECK(!b[0]);
  BOOST_CHECK(b[1]);
  BOOST_CHECK(!b[2]);
  BOOST_CHECK_EQUAL(multi_array.ByteLength(), 6);
  BOOST_CHECK_EQUAL(multi_array.Size(), 3);
}

BOOST_AUTO_TEST_CASE(two_different_types) {
  MultiArray<int, bool> multi_array(3, false);
  int* a = multi_array.Get<0>();
  bool* b = multi_array.Get<1>();
  BOOST_CHECK(a);
  BOOST_CHECK(b);
  a[0] = 7;
  a[1] = 42;
  a[2] = 1982;
  b[0] = true;
  b[1] = false;
  b[2] = true;
  BOOST_CHECK_EQUAL(a[0], 7);
  BOOST_CHECK_EQUAL(a[1], 42);
  BOOST_CHECK_EQUAL(a[2], 1982);
  BOOST_CHECK(b[0]);
  BOOST_CHECK(!b[1]);
  BOOST_CHECK(b[2]);
  // alignment may make it larger, hence the greater or equal comparison
  BOOST_CHECK_GE(multi_array.ByteLength(), 3 * (1 + sizeof(int)));
  BOOST_CHECK_EQUAL(multi_array.ByteLength() % sizeof(int), 0);
  BOOST_CHECK_EQUAL(multi_array.Size(), 3);
}

BOOST_AUTO_TEST_CASE(zero_initialization) {
  constexpr size_t kSize = 7;
  MultiArray<std::complex<float>, float> multi_array(kSize, true);
  BOOST_CHECK_EQUAL(multi_array.ByteLength(), sizeof(float) * 3 * kSize);
  BOOST_CHECK_EQUAL(multi_array.Size(), kSize);
  for (const std::complex<float>& value : multi_array.Span<0>()) {
    BOOST_CHECK_EQUAL(value, std::complex<float>());
  }
}

BOOST_AUTO_TEST_CASE(move_and_copy) {
  constexpr size_t kSize = 3;
  MultiArray<int, char> multi_array(kSize, true);
  multi_array.Get<0>()[1] = 42;
  multi_array.Get<1>()[2] = 13;

  MultiArray<int, char> moved(std::move(multi_array));
  BOOST_REQUIRE_EQUAL(moved.Size(), kSize);
  BOOST_CHECK_EQUAL(moved.Get<0>()[1], 42);
  BOOST_CHECK_EQUAL(moved.Get<1>()[2], 13);
  BOOST_CHECK(!multi_array);

  MultiArray<int, char> copy(moved);
  BOOST_REQUIRE_EQUAL(copy.Size(), kSize);
  BOOST_CHECK_EQUAL(moved.Get<0>()[1], 42);
  BOOST_CHECK_EQUAL(moved.Get<1>()[2], 13);

  multi_array = std::move(moved);
  BOOST_REQUIRE_EQUAL(multi_array.Size(), kSize);
  BOOST_CHECK_EQUAL(multi_array.Get<0>()[1], 42);
  BOOST_CHECK_EQUAL(multi_array.Get<1>()[2], 13);
  BOOST_CHECK(!moved);

  copy.Clear();
  BOOST_CHECK(!copy);
  BOOST_CHECK_EQUAL(copy.Size(), 0);

  copy = multi_array;
  BOOST_REQUIRE_EQUAL(copy.Size(), kSize);
  BOOST_CHECK_EQUAL(copy.Get<0>()[1], 42);
  BOOST_CHECK_EQUAL(copy.Get<1>()[2], 13);

  // Can we copy empty arrays?
  moved = std::move(multi_array);
  copy = multi_array;
  BOOST_CHECK(!copy);
  moved = std::move(multi_array);
  BOOST_CHECK(!moved);
}

BOOST_AUTO_TEST_CASE(resize) {
  aocommon::MultiArray<float, char> multi_array;

  multi_array.Resize(3);
  BOOST_CHECK_EQUAL(multi_array.Size(), 3);
  for (float value : multi_array.Span<0>()) BOOST_CHECK_EQUAL(value, 0.0f);
  for (char value : multi_array.Span<1>()) BOOST_CHECK_EQUAL(value, 0);
  std::iota(multi_array.Span<0>().begin(), multi_array.Span<0>().end(), 1.0f);
  std::iota(multi_array.Span<1>().begin(), multi_array.Span<1>().end(), 4);

  // enlarging resize
  multi_array.Resize(5);
  BOOST_CHECK_EQUAL(multi_array.Size(), 5);
  for (size_t i = 0; i != 3; ++i) {
    BOOST_CHECK_CLOSE_FRACTION(multi_array.Span<0>()[i], i + 1, 1e-6);
    BOOST_CHECK_EQUAL(multi_array.Span<1>()[i], i + 4);
  }
  for (size_t i = 3; i != 5; ++i) {
    BOOST_CHECK_EQUAL(multi_array.Span<0>()[i], 0.0f);
    BOOST_CHECK_EQUAL(multi_array.Span<1>()[i], 0);
  }

  // truncating resize
  multi_array.Resize(2);
  BOOST_CHECK_EQUAL(multi_array.Size(), 2);
  for (size_t i = 0; i != 2; ++i) {
    BOOST_CHECK_CLOSE_FRACTION(multi_array.Span<0>()[i], i + 1, 1e-6);
    BOOST_CHECK_EQUAL(multi_array.Span<1>()[i], i + 4);
  }

  // special case...
  multi_array.Resize(0);
  BOOST_CHECK(!multi_array);
  BOOST_CHECK_EQUAL(multi_array.Size(), 0);
}

BOOST_AUTO_TEST_CASE(move_only_type) {
  constexpr size_t kSize = 7;
  MultiArray<std::unique_ptr<float>, std::unique_ptr<float>> multi_array(kSize, true);
  BOOST_CHECK_GE(multi_array.ByteLength(), kSize);
  BOOST_CHECK_EQUAL(multi_array.Size(), kSize);
  for (size_t i = 0; i != kSize; ++i) {
    BOOST_CHECK(!multi_array.Get<0>()[i]);
  }
}

BOOST_AUTO_TEST_SUITE_END()

}  // namespace aocommon
