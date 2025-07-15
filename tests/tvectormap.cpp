#include <aocommon/vectormap.h>

#include <thread>

#include <boost/test/unit_test.hpp>

using aocommon::VectorMap;

BOOST_AUTO_TEST_SUITE(vector_map)

BOOST_AUTO_TEST_CASE(empty) {
  const VectorMap<double> map;
  BOOST_CHECK(map.Empty());
  BOOST_CHECK_EQUAL(map.Size(), 0);
  BOOST_CHECK(map.begin() == map.end());
  BOOST_CHECK(map.Find(3) == map.end());
}

BOOST_AUTO_TEST_CASE(indexing) {
  VectorMap<char> map;
  BOOST_CHECK_EQUAL(map.AlwaysEmplace(1, 'c'), 'c');
  BOOST_CHECK(!map.Empty());
  BOOST_CHECK(map.begin() != map.end());
  BOOST_CHECK_EQUAL(*map.Find(1), 'c');
  BOOST_CHECK_EQUAL(map[1], 'c');
  BOOST_CHECK(map.Find(2) == map.end());

  map[0] = 'a';
  BOOST_CHECK_EQUAL(map[0], 'a');
  BOOST_CHECK_EQUAL(map[1], 'c');

  map[1] = 'b';
  BOOST_CHECK_EQUAL(map[0], 'a');
  BOOST_CHECK_EQUAL(map[1], 'b');

  map.EmplaceBack('c');

  BOOST_CHECK_EQUAL(*map.begin(), 'a');
  BOOST_CHECK_EQUAL(*(map.begin() + 1), 'b');
  BOOST_CHECK_EQUAL(*(map.begin() + 2), 'c');
  BOOST_CHECK(map.begin() + 3 == map.end());

  map.Clear();
  BOOST_CHECK(map.Empty());
}

BOOST_AUTO_TEST_SUITE_END()
