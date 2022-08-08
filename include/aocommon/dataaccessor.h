#ifndef AOCOMMON_DATA_ACCESSOR_H_
#define AOCOMMON_DATA_ACCESSOR_H_

#include <cstddef>

namespace aocommon {

/**
 * @brief Abstract interface for loading and storing a data buffer.
 *
 * A DataAccessor object knows how to store a data buffer and load it back
 * later. When used in an interface, the caller can implement storing the data
 * in different ways (e.g. on disk, in memory, etc).
 *
 * @tparam T The type of the elements in the data buffer.
 */
template <typename T>
class DataAccessor {
 public:
  virtual ~DataAccessor() {}

  /**
   * Get the size of the data, before loading or storing the data.
   * @return The number of elements in the data buffer.
   */
  virtual size_t Size() const = 0;

  /**
   * @brief Load the data.
   *
   * @param data Location where the image data will be loaded into.
   */
  virtual void Load(T* data) const = 0;

  /**
   * @brief Store the data, so it can be loaded back later.
   *
   * @param data Location of the data that must be stored.
   */
  virtual void Store(const T* data) = 0;
};

}  // namespace aocommon

#endif