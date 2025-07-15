#ifndef AOCOMMON_CONSECUTIVE_MAP_H_
#define AOCOMMON_CONSECUTIVE_MAP_H_

#include <cstring>
#include <vector>

namespace aocommon {

/**
 * A map-like class whose key is a size_t, and the allowed keys are assumed to
 * span a small range around zero. It uses a vector indexed by the key, which
 * means that inserting a value with key 9 into the map will cause the map to
 * have 10 elements; 9 of which are default constructed (i.e., keys 0-8).
 *
 * It mixes functionality of a vector and a map, and aims at being fast.
 *
 * If it is necessary to know if a value exists in the map, the type can be
 * wrapped in a std::optional.
 */
template <typename T>
class VectorMap {
 public:
  using key_type = size_t;
  using mapped_type = T;
  using value_type = T;
  using iterator = typename std::vector<T>::iterator;
  using const_iterator = typename std::vector<T>::const_iterator;

  VectorMap() = default;

  VectorMap(size_t size) : data_(size) {}

  VectorMap(std::initializer_list<T> list) : data_(std::move(list)) {}

  /**
   * Get value belonging to a key. Unlike indexing into a std::map, the key must
   * exist in the vectormap.
   */
  T& operator[](key_type index) { return data_[index]; }

  const T& operator[](key_type index) const { return data_[index]; }

  /**
   * Construct a value in-place. The behaviour of this function is different
   * from std::map::emplace() in that it unconditionally assigns the value, even
   * when it already exists in the container. The reason for that is that a
   * consecutive map does not know if a value is explicitly inserted or created
   * because it was used as filling for inserting a higher key, i.e.:
   *
   *     consecutive_map.AlwaysEmplace(10, a);
   *     consecutive_map.AlwaysEmplace(5, b);
   *
   * If AlwaysEmplace() wouldn't store if the key exists, key 5 would be left
   * default constructed.
   */
  template <typename... Args>
  T& AlwaysEmplace(key_type index, Args&&... args) {
    if (index >= data_.size()) {
      data_.resize(index);
      return data_.emplace_back(std::forward<Args>(args)...);
    } else {
      data_[index] = T(std::forward<Args>(args)...);
      return data_[index];
    }
  }

  template <typename... Args>
  T& EmplaceBack(Args&&... args) {
    return data_.emplace_back(std::forward<Args>(args)...);
  }

  iterator begin() { return data_.begin(); }
  iterator end() { return data_.end(); }
  const_iterator begin() const { return data_.begin(); }
  const_iterator end() const { return data_.end(); }

  void Clear() { data_.clear(); }
  bool Empty() const { return data_.empty(); }
  /**
   * Like std::map::find(), returns an iterator to the value with the
   * given key, or returns end() otherwise.
   */
  iterator Find(key_type index) {
    return index < data_.size() ? data_.begin() + index : data_.end();
  }
  const_iterator Find(key_type index) const {
    return const_cast<VectorMap&>(*this).Find(index);
  }
  size_t Size() const { return data_.size(); }

 private:
  std::vector<T> data_;
};

}  // namespace aocommon

#endif
