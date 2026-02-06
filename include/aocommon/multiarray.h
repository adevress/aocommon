#ifndef AOCOMMON_MULTI_ARRAY_H_
#define AOCOMMON_MULTI_ARRAY_H_

#include <algorithm>
#include <cstring>
#include <span>
#include <tuple>

namespace aocommon {
namespace details {

/**
 * Calculate size of all types combined.
 */
template <typename T>
constexpr size_t MultiArraySize(size_t size) {
  return sizeof(T) * size;
}

template <typename T, typename S, typename... R>
constexpr size_t MultiArraySize(size_t size) {
  return sizeof(T) * size + MultiArraySize<S, R...>(size);
}

/**
 * Calculate size including any filling space due to alignment.
 */
template <typename FirstType, typename... T>
constexpr size_t AlignedMultiArraySize(size_t size) {
  const size_t align = alignof(FirstType);
  const size_t s = MultiArraySize<FirstType, T...>(size);
  if (s % align == 0) return s;

  return s + align - (s % align);
}

/**
 * Helper function to retrieve the nth array.
 * @tparam Element what array to return (by index)
 */
template <size_t Element, typename FirstType, typename... Types>
static constexpr std::tuple_element_t<Element, std::tuple<FirstType, Types...>>*
Get(std::byte* data, size_t size) {
  if constexpr (Element == 0)
    return reinterpret_cast<FirstType*>(data);
  else
    return Get<Element - 1, Types...>(data + size * sizeof(FirstType), size);
}

template <size_t Element, typename FirstType, typename... Types>
static constexpr const std::tuple_element_t<Element,
                                            std::tuple<FirstType, Types...>>*
Get(const std::byte* data, size_t size) {
  if constexpr (Element == 0) return reinterpret_cast<FirstType*>(data);

  return Get<Element - 1, Types...>(data + size * sizeof(FirstType), size);
}

/**
 * Value initialize all arrays of a multi-array storage.
 */
template <typename FirstType, typename... OtherTypes>
static void Initialize(std::byte* data, size_t size) {
  std::uninitialized_value_construct_n(reinterpret_cast<FirstType*>(data),
                                       size);
  if constexpr (sizeof...(OtherTypes) != 0)
    Initialize<OtherTypes...>(data + size * sizeof(FirstType), size);
}

/**
 * Helper type that can determine at compile time if a parameter pack is
 * (weakly) ordered by decreasing alignment.
 * The field @c HasCorrectAlignmentOrdering::value will be @c true when
 * correctly ordered.
 */
template <typename... OtherTypes>
class HasCorrectAlignmentOrdering;

template <>
class HasCorrectAlignmentOrdering<> : public std::bool_constant<true> {};

template <typename FirstType, typename... OtherTypes>
class HasCorrectAlignmentOrdering<FirstType, OtherTypes...>
    : public std::conjunction<
          HasCorrectAlignmentOrdering<OtherTypes...>,
          std::bool_constant<(alignof(OtherTypes) <= alignof(FirstType))>...> {
};

}  // namespace details

/**
 * A MultiArray holds several dynamically allocated arrays that are of the same
 * size. It can be useful to use instead of several separately declared arrays,
 * because it only requires one allocation for all arrays, and has to store less
 * data: only one pointer and length for the MultiArray, instead of those for
 * each array. A possible use-case is for example to store the data, model data
 * flags and weights for each measurement set row.
 *
 * More generally, this class is useful for situations where the arrays need to
 * be consecutive for best performance. A std::vector or std::array with an
 * element type of a pair or tuple are alternatives for this class when
 * interleaving the different types is acceptable.
 *
 * For default constructable types, initialization may be skipped, in which the
 * user should write them on first access. The allocated storage is deallocated
 * on destruction.
 *
 * The data are stored contiguously, and aligned according to the first type. To
 * prevent alignment issues, the subsequent types may not need a larger
 * alignment than their previous type. This is checked with a static_assert().
 *
 * Example:
 * @code
 * MultiArray<std::complex<double>, int, bool> triple_array(1000);
 * std::complex<double>* first_array = triple_array.Get<0>();
 * int* second_array = triple_array.Get<1>();
 * bool* third_array = triple_array.Get<2>();
 * @endcode
 */
template <typename... Types>
class MultiArray {
 public:
  using FirstType = std::tuple_element_t<0, std::tuple<Types...>>;

  static_assert(
      details::HasCorrectAlignmentOrdering<Types...>::value,
      "Elements with larger alignment should be placed before elements with "
      "smaller alignment");

  constexpr MultiArray() = default;

  /**
   * Construct and allocate the data for multiple arrays of the given size.
   * @param size Number of elements in each individual array (not the combined
   * size)
   * @param initialize If true, value-construct the arrays. This
   * is only allowed if the type is default constructable.
   */
  explicit MultiArray(size_t size, bool initialize = true)
      : data_(reinterpret_cast<std::byte*>(std::aligned_alloc(
            alignof(FirstType),
            details::AlignedMultiArraySize<Types...>(size)))),
        size_(size) {
    if (initialize) {
      details::Initialize<Types...>(data_, size_);
    } else {
      assert(std::is_default_constructible_v<FirstType>);
    }
  }

  explicit MultiArray(MultiArray<Types...>&& source)
      : data_(source.data_), size_(source.size_) {
    source.data_ = nullptr;
    source.size_ = 0;
  }

  explicit MultiArray(const MultiArray<Types...>& source)
      : data_(reinterpret_cast<std::byte*>(
            std::aligned_alloc(alignof(FirstType), source.ByteLength()))),
        size_(source.size_) {
    std::copy_n(source.data_, source.ByteLength(), data_);
  }

  ~MultiArray() { std::free(data_); }

  constexpr explicit operator bool() const { return data_; }

  /**
   * Number of elements stored in each array.
   */
  constexpr size_t Size() const { return size_; }

  /**
   * Total size in bytes of the storage.
   */
  constexpr size_t ByteLength() const {
    return details::AlignedMultiArraySize<Types...>(size_);
  }

  /**
   * Retrieve one of the stored arrays. The return type of this function is
   * a pointer to the element corresponding to the provided index,
   * e.g.:
   * @code
   * MultiArray<double,short,bool> a;
   * a.Get(0); // returns a double*
   * a.Get(2); // returns a bool*
   * @endcode
   * If the MultiArray is @c const, then a @c const pointer is returned.
   */
  template <size_t index>
  constexpr std::tuple_element_t<index, std::tuple<Types...>>* Get() {
    return details::Get<index, Types...>(data_, size_);
  }

  template <size_t index>
  constexpr const std::tuple_element_t<index, std::tuple<Types...>>* Get()
      const {
    return details::Get<index, Types...>(data_, size_);
  }

  /**
   * Like @ref Get(), this retrieves the nth array, but then returns it
   * as a span. This makes it easy to iterate over an array, e.g.:
   * @code
   * MultiArray<int, bool> arr(10);
   * for(int& value : arr.Span<0>())
   *   value = 3;
   * @endcode
   */
  template <size_t index>
  constexpr std::span<std::tuple_element_t<index, std::tuple<Types...>>>
  Span() {
    return std::span(Get<index>(), size_);
  }

  template <size_t index>
  constexpr std::span<const std::tuple_element_t<index, std::tuple<Types...>>>
  Span() const {
    return std::span(Get<index>(), size_);
  }

 private:
  std::byte* data_ = nullptr;
  size_t size_ = 0;
};

}  // namespace aocommon

#endif
