#include <boost/test/unit_test.hpp>

#include <aocommon/fits/fitsreader.h>
#include <aocommon/fits/fitswriter.h>

BOOST_AUTO_TEST_SUITE(fits)

BOOST_AUTO_TEST_CASE(construction) {
  const size_t width = 32;
  const size_t height = 32;
  const size_t val = 42;

  aocommon::UVector<double> image(width * height, val);

  // Write an image
  aocommon::FitsWriter writer;
  writer.SetImageDimensions(width, height);
  writer.Write("test-image.fits", image.data());

  // Read the image
  aocommon::FitsReader reader("test-image.fits");
  aocommon::UVector<double> imageFromDisk(width * height);
  reader.Read(imageFromDisk.data());

  BOOST_CHECK_EQUAL(reader.ImageWidth(), width);
  BOOST_CHECK_EQUAL(image[0], val);
  BOOST_CHECK_EQUAL_COLLECTIONS(image.begin(), image.end(),
                                imageFromDisk.begin(), imageFromDisk.end());
}

BOOST_AUTO_TEST_SUITE_END()
