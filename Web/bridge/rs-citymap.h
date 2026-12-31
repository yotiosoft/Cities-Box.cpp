#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <new>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#if __cplusplus >= 202002L && !defined(__EMSCRIPTEN__)
#include <ranges>
#endif

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdollar-in-identifier-extension"
#endif // __clang__

namespace rust {
inline namespace cxxbridge1 {
// #include "rust/cxx.h"

#ifndef CXXBRIDGE1_PANIC
#define CXXBRIDGE1_PANIC
template <typename Exception>
void panic [[noreturn]] (const char *msg);
#endif // CXXBRIDGE1_PANIC

struct unsafe_bitcopy_t;

namespace {
template <typename T>
class impl;
} // namespace

template <typename T>
::std::size_t size_of();
template <typename T>
::std::size_t align_of();

#ifndef CXXBRIDGE1_RUST_STRING
#define CXXBRIDGE1_RUST_STRING
class String final {
public:
  String() noexcept;
  String(const String &) noexcept;
  String(String &&) noexcept;
  ~String() noexcept;

  String(const std::string &);
  String(const char *);
  String(const char *, std::size_t);
  String(const char16_t *);
  String(const char16_t *, std::size_t);
#ifdef __cpp_char8_t
  String(const char8_t *s);
  String(const char8_t *s, std::size_t len);
#endif

  static String lossy(const std::string &) noexcept;
  static String lossy(const char *) noexcept;
  static String lossy(const char *, std::size_t) noexcept;
  static String lossy(const char16_t *) noexcept;
  static String lossy(const char16_t *, std::size_t) noexcept;

  String &operator=(const String &) & noexcept;
  String &operator=(String &&) & noexcept;

  explicit operator std::string() const;

  const char *data() const noexcept;
  std::size_t size() const noexcept;
  std::size_t length() const noexcept;
  bool empty() const noexcept;

  const char *c_str() noexcept;

  std::size_t capacity() const noexcept;
  void reserve(size_t new_cap) noexcept;

  using iterator = char *;
  iterator begin() noexcept;
  iterator end() noexcept;

  using const_iterator = const char *;
  const_iterator begin() const noexcept;
  const_iterator end() const noexcept;
  const_iterator cbegin() const noexcept;
  const_iterator cend() const noexcept;

  bool operator==(const String &) const noexcept;
  bool operator!=(const String &) const noexcept;
  bool operator<(const String &) const noexcept;
  bool operator<=(const String &) const noexcept;
  bool operator>(const String &) const noexcept;
  bool operator>=(const String &) const noexcept;

  void swap(String &) noexcept;

  String(unsafe_bitcopy_t, const String &) noexcept;

private:
  struct lossy_t;
  String(lossy_t, const char *, std::size_t) noexcept;
  String(lossy_t, const char16_t *, std::size_t) noexcept;
  friend void swap(String &lhs, String &rhs) noexcept { lhs.swap(rhs); }

  std::array<std::uintptr_t, 3> repr;
};
#endif // CXXBRIDGE1_RUST_STRING

#ifndef CXXBRIDGE1_RUST_SLICE
#define CXXBRIDGE1_RUST_SLICE
namespace detail {
template <bool>
struct copy_assignable_if {};

template <>
struct copy_assignable_if<false> {
  copy_assignable_if() noexcept = default;
  copy_assignable_if(const copy_assignable_if &) noexcept = default;
  copy_assignable_if &operator=(const copy_assignable_if &) & noexcept = delete;
  copy_assignable_if &operator=(copy_assignable_if &&) & noexcept = default;
};
} // namespace detail

template <typename T>
class Slice final
    : private detail::copy_assignable_if<std::is_const<T>::value> {
public:
  using value_type = T;

  Slice() noexcept;
  Slice(T *, std::size_t count) noexcept;

  template <typename C>
  explicit Slice(C &c) : Slice(c.data(), c.size()) {}

  Slice &operator=(const Slice<T> &) & noexcept = default;
  Slice &operator=(Slice<T> &&) & noexcept = default;

  T *data() const noexcept;
  std::size_t size() const noexcept;
  std::size_t length() const noexcept;
  bool empty() const noexcept;

  T &operator[](std::size_t n) const noexcept;
  T &at(std::size_t n) const;
  T &front() const noexcept;
  T &back() const noexcept;

  Slice(const Slice<T> &) noexcept = default;
  ~Slice() noexcept = default;

  class iterator;
  iterator begin() const noexcept;
  iterator end() const noexcept;

  void swap(Slice &) noexcept;

private:
  class uninit;
  Slice(uninit) noexcept;
  friend impl<Slice>;
  friend void sliceInit(void *, const void *, std::size_t) noexcept;
  friend void *slicePtr(const void *) noexcept;
  friend std::size_t sliceLen(const void *) noexcept;

  std::array<std::uintptr_t, 2> repr;
};

#ifdef __cpp_deduction_guides
template <typename C>
explicit Slice(C &c)
    -> Slice<std::remove_reference_t<decltype(*std::declval<C>().data())>>;
#endif // __cpp_deduction_guides

template <typename T>
class Slice<T>::iterator final {
public:
#if __cplusplus >= 202002L && !defined(__EMSCRIPTEN__)
  using iterator_category = std::contiguous_iterator_tag;
#else
  using iterator_category = std::random_access_iterator_tag;
#endif
  using value_type = T;
  using difference_type = std::ptrdiff_t;
  using pointer = typename std::add_pointer<T>::type;
  using reference = typename std::add_lvalue_reference<T>::type;

  reference operator*() const noexcept;
  pointer operator->() const noexcept;
  reference operator[](difference_type) const noexcept;

  iterator &operator++() noexcept;
  iterator operator++(int) noexcept;
  iterator &operator--() noexcept;
  iterator operator--(int) noexcept;

  iterator &operator+=(difference_type) noexcept;
  iterator &operator-=(difference_type) noexcept;
  iterator operator+(difference_type) const noexcept;
  friend inline iterator operator+(difference_type lhs, iterator rhs) noexcept {
    return rhs + lhs;
  }
  iterator operator-(difference_type) const noexcept;
  difference_type operator-(const iterator &) const noexcept;

  bool operator==(const iterator &) const noexcept;
  bool operator!=(const iterator &) const noexcept;
  bool operator<(const iterator &) const noexcept;
  bool operator<=(const iterator &) const noexcept;
  bool operator>(const iterator &) const noexcept;
  bool operator>=(const iterator &) const noexcept;

private:
  friend class Slice;
  void *pos;
  std::size_t stride;
};

#if __cplusplus >= 202002L && !defined(__EMSCRIPTEN__)
static_assert(std::ranges::contiguous_range<rust::Slice<const uint8_t>>);
static_assert(std::contiguous_iterator<rust::Slice<const uint8_t>::iterator>);
#endif

template <typename T>
Slice<T>::Slice() noexcept {
  sliceInit(this, reinterpret_cast<void *>(align_of<T>()), 0);
}

template <typename T>
Slice<T>::Slice(T *s, std::size_t count) noexcept {
  assert(s != nullptr || count == 0);
  sliceInit(this,
            s == nullptr && count == 0
                ? reinterpret_cast<void *>(align_of<T>())
                : const_cast<typename std::remove_const<T>::type *>(s),
            count);
}

template <typename T>
T *Slice<T>::data() const noexcept {
  return reinterpret_cast<T *>(slicePtr(this));
}

template <typename T>
std::size_t Slice<T>::size() const noexcept {
  return sliceLen(this);
}

template <typename T>
std::size_t Slice<T>::length() const noexcept {
  return this->size();
}

template <typename T>
bool Slice<T>::empty() const noexcept {
  return this->size() == 0;
}

template <typename T>
T &Slice<T>::operator[](std::size_t n) const noexcept {
  assert(n < this->size());
  auto ptr = static_cast<char *>(slicePtr(this)) + size_of<T>() * n;
  return *reinterpret_cast<T *>(ptr);
}

template <typename T>
T &Slice<T>::at(std::size_t n) const {
  if (n >= this->size()) {
    panic<std::out_of_range>("rust::Slice index out of range");
  }
  return (*this)[n];
}

template <typename T>
T &Slice<T>::front() const noexcept {
  assert(!this->empty());
  return (*this)[0];
}

template <typename T>
T &Slice<T>::back() const noexcept {
  assert(!this->empty());
  return (*this)[this->size() - 1];
}

template <typename T>
typename Slice<T>::iterator::reference
Slice<T>::iterator::operator*() const noexcept {
  return *static_cast<T *>(this->pos);
}

template <typename T>
typename Slice<T>::iterator::pointer
Slice<T>::iterator::operator->() const noexcept {
  return static_cast<T *>(this->pos);
}

template <typename T>
typename Slice<T>::iterator::reference Slice<T>::iterator::operator[](
    typename Slice<T>::iterator::difference_type n) const noexcept {
  auto ptr = static_cast<char *>(this->pos) + this->stride * n;
  return *reinterpret_cast<T *>(ptr);
}

template <typename T>
typename Slice<T>::iterator &Slice<T>::iterator::operator++() noexcept {
  this->pos = static_cast<char *>(this->pos) + this->stride;
  return *this;
}

template <typename T>
typename Slice<T>::iterator Slice<T>::iterator::operator++(int) noexcept {
  auto ret = iterator(*this);
  this->pos = static_cast<char *>(this->pos) + this->stride;
  return ret;
}

template <typename T>
typename Slice<T>::iterator &Slice<T>::iterator::operator--() noexcept {
  this->pos = static_cast<char *>(this->pos) - this->stride;
  return *this;
}

template <typename T>
typename Slice<T>::iterator Slice<T>::iterator::operator--(int) noexcept {
  auto ret = iterator(*this);
  this->pos = static_cast<char *>(this->pos) - this->stride;
  return ret;
}

template <typename T>
typename Slice<T>::iterator &Slice<T>::iterator::operator+=(
    typename Slice<T>::iterator::difference_type n) noexcept {
  this->pos = static_cast<char *>(this->pos) + this->stride * n;
  return *this;
}

template <typename T>
typename Slice<T>::iterator &Slice<T>::iterator::operator-=(
    typename Slice<T>::iterator::difference_type n) noexcept {
  this->pos = static_cast<char *>(this->pos) - this->stride * n;
  return *this;
}

template <typename T>
typename Slice<T>::iterator Slice<T>::iterator::operator+(
    typename Slice<T>::iterator::difference_type n) const noexcept {
  auto ret = iterator(*this);
  ret.pos = static_cast<char *>(this->pos) + this->stride * n;
  return ret;
}

template <typename T>
typename Slice<T>::iterator Slice<T>::iterator::operator-(
    typename Slice<T>::iterator::difference_type n) const noexcept {
  auto ret = iterator(*this);
  ret.pos = static_cast<char *>(this->pos) - this->stride * n;
  return ret;
}

template <typename T>
typename Slice<T>::iterator::difference_type
Slice<T>::iterator::operator-(const iterator &other) const noexcept {
  auto diff = std::distance(static_cast<char *>(other.pos),
                            static_cast<char *>(this->pos));
  return diff / static_cast<typename Slice<T>::iterator::difference_type>(
                    this->stride);
}

template <typename T>
bool Slice<T>::iterator::operator==(const iterator &other) const noexcept {
  return this->pos == other.pos;
}

template <typename T>
bool Slice<T>::iterator::operator!=(const iterator &other) const noexcept {
  return this->pos != other.pos;
}

template <typename T>
bool Slice<T>::iterator::operator<(const iterator &other) const noexcept {
  return this->pos < other.pos;
}

template <typename T>
bool Slice<T>::iterator::operator<=(const iterator &other) const noexcept {
  return this->pos <= other.pos;
}

template <typename T>
bool Slice<T>::iterator::operator>(const iterator &other) const noexcept {
  return this->pos > other.pos;
}

template <typename T>
bool Slice<T>::iterator::operator>=(const iterator &other) const noexcept {
  return this->pos >= other.pos;
}

template <typename T>
typename Slice<T>::iterator Slice<T>::begin() const noexcept {
  iterator it;
  it.pos = slicePtr(this);
  it.stride = size_of<T>();
  return it;
}

template <typename T>
typename Slice<T>::iterator Slice<T>::end() const noexcept {
  iterator it = this->begin();
  it.pos = static_cast<char *>(it.pos) + it.stride * this->size();
  return it;
}

template <typename T>
void Slice<T>::swap(Slice &rhs) noexcept {
  std::swap(*this, rhs);
}
#endif // CXXBRIDGE1_RUST_SLICE

#ifndef CXXBRIDGE1_RUST_BOX
#define CXXBRIDGE1_RUST_BOX
template <typename T>
class Box final {
public:
  using element_type = T;
  using const_pointer =
      typename std::add_pointer<typename std::add_const<T>::type>::type;
  using pointer = typename std::add_pointer<T>::type;

  Box() = delete;
  Box(Box &&) noexcept;
  ~Box() noexcept;

  explicit Box(const T &);
  explicit Box(T &&);

  Box &operator=(Box &&) & noexcept;

  const T *operator->() const noexcept;
  const T &operator*() const noexcept;
  T *operator->() noexcept;
  T &operator*() noexcept;

  template <typename... Fields>
  static Box in_place(Fields &&...);

  void swap(Box &) noexcept;

  static Box from_raw(T *) noexcept;

  T *into_raw() noexcept;

  /* Deprecated */ using value_type = element_type;

private:
  class uninit;
  class allocation;
  Box(uninit) noexcept;
  void drop() noexcept;

  friend void swap(Box &lhs, Box &rhs) noexcept { lhs.swap(rhs); }

  T *ptr;
};

template <typename T>
class Box<T>::uninit {};

template <typename T>
class Box<T>::allocation {
  static T *alloc() noexcept;
  static void dealloc(T *) noexcept;

public:
  allocation() noexcept : ptr(alloc()) {}
  ~allocation() noexcept {
    if (this->ptr) {
      dealloc(this->ptr);
    }
  }
  T *ptr;
};

template <typename T>
Box<T>::Box(Box &&other) noexcept : ptr(other.ptr) {
  other.ptr = nullptr;
}

template <typename T>
Box<T>::Box(const T &val) {
  allocation alloc;
  ::new (alloc.ptr) T(val);
  this->ptr = alloc.ptr;
  alloc.ptr = nullptr;
}

template <typename T>
Box<T>::Box(T &&val) {
  allocation alloc;
  ::new (alloc.ptr) T(std::move(val));
  this->ptr = alloc.ptr;
  alloc.ptr = nullptr;
}

template <typename T>
Box<T>::~Box() noexcept {
  if (this->ptr) {
    this->drop();
  }
}

template <typename T>
Box<T> &Box<T>::operator=(Box &&other) & noexcept {
  if (this->ptr) {
    this->drop();
  }
  this->ptr = other.ptr;
  other.ptr = nullptr;
  return *this;
}

template <typename T>
const T *Box<T>::operator->() const noexcept {
  return this->ptr;
}

template <typename T>
const T &Box<T>::operator*() const noexcept {
  return *this->ptr;
}

template <typename T>
T *Box<T>::operator->() noexcept {
  return this->ptr;
}

template <typename T>
T &Box<T>::operator*() noexcept {
  return *this->ptr;
}

template <typename T>
template <typename... Fields>
Box<T> Box<T>::in_place(Fields &&...fields) {
  allocation alloc;
  auto ptr = alloc.ptr;
  ::new (ptr) T{std::forward<Fields>(fields)...};
  alloc.ptr = nullptr;
  return from_raw(ptr);
}

template <typename T>
void Box<T>::swap(Box &rhs) noexcept {
  using std::swap;
  swap(this->ptr, rhs.ptr);
}

template <typename T>
Box<T> Box<T>::from_raw(T *raw) noexcept {
  Box box = uninit{};
  box.ptr = raw;
  return box;
}

template <typename T>
T *Box<T>::into_raw() noexcept {
  T *raw = this->ptr;
  this->ptr = nullptr;
  return raw;
}

template <typename T>
Box<T>::Box(uninit) noexcept {}
#endif // CXXBRIDGE1_RUST_BOX

#ifndef CXXBRIDGE1_RUST_BITCOPY_T
#define CXXBRIDGE1_RUST_BITCOPY_T
struct unsafe_bitcopy_t final {
  explicit unsafe_bitcopy_t() = default;
};
#endif // CXXBRIDGE1_RUST_BITCOPY_T

#ifndef CXXBRIDGE1_RUST_VEC
#define CXXBRIDGE1_RUST_VEC
template <typename T>
class Vec final {
public:
  using value_type = T;

  Vec() noexcept;
  Vec(std::initializer_list<T>);
  Vec(const Vec &);
  Vec(Vec &&) noexcept;
  ~Vec() noexcept;

  Vec &operator=(Vec &&) & noexcept;
  Vec &operator=(const Vec &) &;

  std::size_t size() const noexcept;
  bool empty() const noexcept;
  const T *data() const noexcept;
  T *data() noexcept;
  std::size_t capacity() const noexcept;

  const T &operator[](std::size_t n) const noexcept;
  const T &at(std::size_t n) const;
  const T &front() const noexcept;
  const T &back() const noexcept;

  T &operator[](std::size_t n) noexcept;
  T &at(std::size_t n);
  T &front() noexcept;
  T &back() noexcept;

  void reserve(std::size_t new_cap);
  void push_back(const T &value);
  void push_back(T &&value);
  template <typename... Args>
  void emplace_back(Args &&...args);
  void truncate(std::size_t len);
  void clear();

  using iterator = typename Slice<T>::iterator;
  iterator begin() noexcept;
  iterator end() noexcept;

  using const_iterator = typename Slice<const T>::iterator;
  const_iterator begin() const noexcept;
  const_iterator end() const noexcept;
  const_iterator cbegin() const noexcept;
  const_iterator cend() const noexcept;

  void swap(Vec &) noexcept;

  Vec(unsafe_bitcopy_t, const Vec &) noexcept;

private:
  void reserve_total(std::size_t new_cap) noexcept;
  void set_len(std::size_t len) noexcept;
  void drop() noexcept;

  friend void swap(Vec &lhs, Vec &rhs) noexcept { lhs.swap(rhs); }

  std::array<std::uintptr_t, 3> repr;
};

template <typename T>
Vec<T>::Vec(std::initializer_list<T> init) : Vec{} {
  this->reserve_total(init.size());
  std::move(init.begin(), init.end(), std::back_inserter(*this));
}

template <typename T>
Vec<T>::Vec(const Vec &other) : Vec() {
  this->reserve_total(other.size());
  std::copy(other.begin(), other.end(), std::back_inserter(*this));
}

template <typename T>
Vec<T>::Vec(Vec &&other) noexcept : repr(other.repr) {
  new (&other) Vec();
}

template <typename T>
Vec<T>::~Vec() noexcept {
  this->drop();
}

template <typename T>
Vec<T> &Vec<T>::operator=(Vec &&other) & noexcept {
  this->drop();
  this->repr = other.repr;
  new (&other) Vec();
  return *this;
}

template <typename T>
Vec<T> &Vec<T>::operator=(const Vec &other) & {
  if (this != &other) {
    this->drop();
    new (this) Vec(other);
  }
  return *this;
}

template <typename T>
bool Vec<T>::empty() const noexcept {
  return this->size() == 0;
}

template <typename T>
T *Vec<T>::data() noexcept {
  return const_cast<T *>(const_cast<const Vec<T> *>(this)->data());
}

template <typename T>
const T &Vec<T>::operator[](std::size_t n) const noexcept {
  assert(n < this->size());
  auto data = reinterpret_cast<const char *>(this->data());
  return *reinterpret_cast<const T *>(data + n * size_of<T>());
}

template <typename T>
const T &Vec<T>::at(std::size_t n) const {
  if (n >= this->size()) {
    panic<std::out_of_range>("rust::Vec index out of range");
  }
  return (*this)[n];
}

template <typename T>
const T &Vec<T>::front() const noexcept {
  assert(!this->empty());
  return (*this)[0];
}

template <typename T>
const T &Vec<T>::back() const noexcept {
  assert(!this->empty());
  return (*this)[this->size() - 1];
}

template <typename T>
T &Vec<T>::operator[](std::size_t n) noexcept {
  assert(n < this->size());
  auto data = reinterpret_cast<char *>(this->data());
  return *reinterpret_cast<T *>(data + n * size_of<T>());
}

template <typename T>
T &Vec<T>::at(std::size_t n) {
  if (n >= this->size()) {
    panic<std::out_of_range>("rust::Vec index out of range");
  }
  return (*this)[n];
}

template <typename T>
T &Vec<T>::front() noexcept {
  assert(!this->empty());
  return (*this)[0];
}

template <typename T>
T &Vec<T>::back() noexcept {
  assert(!this->empty());
  return (*this)[this->size() - 1];
}

template <typename T>
void Vec<T>::reserve(std::size_t new_cap) {
  this->reserve_total(new_cap);
}

template <typename T>
void Vec<T>::push_back(const T &value) {
  this->emplace_back(value);
}

template <typename T>
void Vec<T>::push_back(T &&value) {
  this->emplace_back(std::move(value));
}

template <typename T>
template <typename... Args>
void Vec<T>::emplace_back(Args &&...args) {
  auto size = this->size();
  this->reserve_total(size + 1);
  ::new (reinterpret_cast<T *>(reinterpret_cast<char *>(this->data()) +
                               size * size_of<T>()))
      T(std::forward<Args>(args)...);
  this->set_len(size + 1);
}

template <typename T>
void Vec<T>::clear() {
  this->truncate(0);
}

template <typename T>
typename Vec<T>::iterator Vec<T>::begin() noexcept {
  return Slice<T>(this->data(), this->size()).begin();
}

template <typename T>
typename Vec<T>::iterator Vec<T>::end() noexcept {
  return Slice<T>(this->data(), this->size()).end();
}

template <typename T>
typename Vec<T>::const_iterator Vec<T>::begin() const noexcept {
  return this->cbegin();
}

template <typename T>
typename Vec<T>::const_iterator Vec<T>::end() const noexcept {
  return this->cend();
}

template <typename T>
typename Vec<T>::const_iterator Vec<T>::cbegin() const noexcept {
  return Slice<const T>(this->data(), this->size()).begin();
}

template <typename T>
typename Vec<T>::const_iterator Vec<T>::cend() const noexcept {
  return Slice<const T>(this->data(), this->size()).end();
}

template <typename T>
void Vec<T>::swap(Vec &rhs) noexcept {
  using std::swap;
  swap(this->repr, rhs.repr);
}

template <typename T>
Vec<T>::Vec(unsafe_bitcopy_t, const Vec &bits) noexcept : repr(bits.repr) {}
#endif // CXXBRIDGE1_RUST_VEC

#ifndef CXXBRIDGE1_RUST_OPAQUE
#define CXXBRIDGE1_RUST_OPAQUE
class Opaque {
public:
  Opaque() = delete;
  Opaque(const Opaque &) = delete;
  ~Opaque() = delete;
};
#endif // CXXBRIDGE1_RUST_OPAQUE

#ifndef CXXBRIDGE1_IS_COMPLETE
#define CXXBRIDGE1_IS_COMPLETE
namespace detail {
namespace {
template <typename T, typename = std::size_t>
struct is_complete : std::false_type {};
template <typename T>
struct is_complete<T, decltype(sizeof(T))> : std::true_type {};
} // namespace
} // namespace detail
#endif // CXXBRIDGE1_IS_COMPLETE

#ifndef CXXBRIDGE1_LAYOUT
#define CXXBRIDGE1_LAYOUT
class layout {
  template <typename T>
  friend std::size_t size_of();
  template <typename T>
  friend std::size_t align_of();
  template <typename T>
  static typename std::enable_if<std::is_base_of<Opaque, T>::value,
                                 std::size_t>::type
  do_size_of() {
    return T::layout::size();
  }
  template <typename T>
  static typename std::enable_if<!std::is_base_of<Opaque, T>::value,
                                 std::size_t>::type
  do_size_of() {
    return sizeof(T);
  }
  template <typename T>
  static
      typename std::enable_if<detail::is_complete<T>::value, std::size_t>::type
      size_of() {
    return do_size_of<T>();
  }
  template <typename T>
  static typename std::enable_if<std::is_base_of<Opaque, T>::value,
                                 std::size_t>::type
  do_align_of() {
    return T::layout::align();
  }
  template <typename T>
  static typename std::enable_if<!std::is_base_of<Opaque, T>::value,
                                 std::size_t>::type
  do_align_of() {
    return alignof(T);
  }
  template <typename T>
  static
      typename std::enable_if<detail::is_complete<T>::value, std::size_t>::type
      align_of() {
    return do_align_of<T>();
  }
};

template <typename T>
std::size_t size_of() {
  return layout::size_of<T>();
}

template <typename T>
std::size_t align_of() {
  return layout::align_of<T>();
}
#endif // CXXBRIDGE1_LAYOUT
} // namespace cxxbridge1
} // namespace rust

#if __cplusplus >= 201402L
#define CXX_DEFAULT_VALUE(value) = value
#else
#define CXX_DEFAULT_VALUE(value)
#endif

namespace rust {
  namespace citymap {
    struct RawTileData;
    enum class ConnectableConnectionStatus : ::std::uint8_t;
    struct ConnectableConnectionRequest;
    struct ConnectableConnectionDecision;
    struct ConnectableRemovalDecision;
    struct ConnectableNetworkNode;
    struct ConnectableNetworkEdge;
    struct ConnectableNetworkAnalysis;
    struct TimeStruct;
    struct RCOIFstruct;
    enum class SimulationSpeed : ::std::uint8_t;
    enum class Weather : ::std::uint8_t;
    struct CitySettings;
    struct SimulationSnapshot;
    struct BudgetSettings;
    struct TaxSettings;
    struct ResidentialTileState;
    struct WorkPlaceTileState;
    struct SchoolTileState;
    struct DemandTileState;
    struct TileRateState;
    struct RateEffect;
    struct SpecialDemandState;
    struct SimulationObjectState;
    struct SimulationUpdate;
    struct LoadedObjectData;
    struct LoadedTileObjectData;
    struct LoadedRateData;
    struct LoadedWorkPlaceData;
    struct LoadedSchoolData;
    struct LoadedTileData;
    struct LoadedCityData;
    struct LoadCityResult;
    struct BuildTile;
    struct BuildOption;
    struct BuildRequest;
    struct BuildPlacement;
    struct BuildDecision;
    enum class ZoneKind : ::std::int32_t;
    enum class DistrictKind : ::std::uint8_t;
    enum class NoiseBand : ::std::uint8_t;
    struct ZoneAddon;
    struct ZoningInputs;
    struct ZoneBuilding;
    struct CityStatistics;
    struct MonthlyCityRecord;
    struct CityInformation;
    struct AutosaveEntry;
    struct RustCityMap;
  }
}

namespace rust {
namespace citymap {
#ifndef CXXBRIDGE1_STRUCT_rust$citymap$RawTileData
#define CXXBRIDGE1_STRUCT_rust$citymap$RawTileData
struct RawTileData final {
  ::std::int32_t residents CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_commercial CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_office CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_industrial CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_farm CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_public CXX_DEFAULT_VALUE(0);
  ::std::int32_t students CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$RawTileData

#ifndef CXXBRIDGE1_ENUM_rust$citymap$ConnectableConnectionStatus
#define CXXBRIDGE1_ENUM_rust$citymap$ConnectableConnectionStatus
enum class ConnectableConnectionStatus : ::std::uint8_t {
  Apply = 0,
  AlreadyConnected = 1,
  InvalidDirection = 2,
};
#endif // CXXBRIDGE1_ENUM_rust$citymap$ConnectableConnectionStatus

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ConnectableConnectionRequest
#define CXXBRIDGE1_STRUCT_rust$citymap$ConnectableConnectionRequest
struct ConnectableConnectionRequest final {
  ::std::int32_t from_x CXX_DEFAULT_VALUE(0);
  ::std::int32_t from_y CXX_DEFAULT_VALUE(0);
  ::std::int32_t to_x CXX_DEFAULT_VALUE(0);
  ::std::int32_t to_y CXX_DEFAULT_VALUE(0);
  ::std::int32_t current_direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t current_type CXX_DEFAULT_VALUE(0);
  bool allow_diagonal CXX_DEFAULT_VALUE(false);
  bool from_here CXX_DEFAULT_VALUE(false);
  bool connection_slot_occupied CXX_DEFAULT_VALUE(false);
  bool force_type CXX_DEFAULT_VALUE(false);
  ::std::int32_t forced_type CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ConnectableConnectionRequest

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ConnectableConnectionDecision
#define CXXBRIDGE1_STRUCT_rust$citymap$ConnectableConnectionDecision
struct ConnectableConnectionDecision final {
  ::rust::citymap::ConnectableConnectionStatus status;
  ::std::int32_t relative_direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t updated_direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t updated_type CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ConnectableConnectionDecision

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ConnectableRemovalDecision
#define CXXBRIDGE1_STRUCT_rust$citymap$ConnectableRemovalDecision
struct ConnectableRemovalDecision final {
  ::std::int32_t updated_direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t updated_type CXX_DEFAULT_VALUE(0);
  bool isolated CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ConnectableRemovalDecision

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkNode
#define CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkNode
struct ConnectableNetworkNode final {
  ::std::int32_t object_id CXX_DEFAULT_VALUE(0);
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t connectable_kind CXX_DEFAULT_VALUE(0);
  ::std::int32_t direction_id CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::std::int32_t> category_ids;
  bool under_construction CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkNode

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkEdge
#define CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkEdge
struct ConnectableNetworkEdge final {
  ::std::int32_t from_object_id CXX_DEFAULT_VALUE(0);
  ::std::int32_t to_object_id CXX_DEFAULT_VALUE(0);
  ::std::int32_t from_direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t to_direction CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkEdge

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkAnalysis
#define CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkAnalysis
struct ConnectableNetworkAnalysis final {
  ::std::int32_t component_count CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::std::int32_t> component_ids;
  ::rust::Vec<::std::int32_t> isolated_object_ids;
  ::rust::Vec<::std::int32_t> unfinished_isolated_object_ids;
  ::rust::Vec<::std::int32_t> duplicate_object_ids;
  ::rust::Vec<::std::int32_t> invalid_edge_indices;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ConnectableNetworkAnalysis

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$TimeStruct
#define CXXBRIDGE1_STRUCT_rust$citymap$TimeStruct
struct TimeStruct final {
  ::std::int32_t year CXX_DEFAULT_VALUE(0);
  ::std::int32_t month CXX_DEFAULT_VALUE(0);
  ::std::int32_t date CXX_DEFAULT_VALUE(0);
  ::std::int32_t hour CXX_DEFAULT_VALUE(0);
  ::std::int32_t minutes CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$TimeStruct

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$RCOIFstruct
#define CXXBRIDGE1_STRUCT_rust$citymap$RCOIFstruct
struct RCOIFstruct final {
  double residential CXX_DEFAULT_VALUE(0);
  double commercial CXX_DEFAULT_VALUE(0);
  double office CXX_DEFAULT_VALUE(0);
  double industrial CXX_DEFAULT_VALUE(0);
  double farm CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$RCOIFstruct

#ifndef CXXBRIDGE1_ENUM_rust$citymap$SimulationSpeed
#define CXXBRIDGE1_ENUM_rust$citymap$SimulationSpeed
enum class SimulationSpeed : ::std::uint8_t {
  Slow = 1,
  Normal = 4,
  Fast = 8,
  VeryFast = 12,
  Maximum = 40,
};
#endif // CXXBRIDGE1_ENUM_rust$citymap$SimulationSpeed

#ifndef CXXBRIDGE1_ENUM_rust$citymap$Weather
#define CXXBRIDGE1_ENUM_rust$citymap$Weather
enum class Weather : ::std::uint8_t {
  Sunny = 0,
  Rain = 1,
  Snow = 2,
};
#endif // CXXBRIDGE1_ENUM_rust$citymap$Weather

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$CitySettings
#define CXXBRIDGE1_STRUCT_rust$citymap$CitySettings
struct CitySettings final {
  ::rust::String city_name;
  ::rust::String mayor_name;
  bool change_weather CXX_DEFAULT_VALUE(false);
  bool dark_on_night CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$CitySettings

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$SimulationSnapshot
#define CXXBRIDGE1_STRUCT_rust$citymap$SimulationSnapshot
struct SimulationSnapshot final {
  bool paused CXX_DEFAULT_VALUE(false);
  ::rust::citymap::SimulationSpeed speed;
  ::rust::citymap::TimeStruct time;
  ::std::int32_t population CXX_DEFAULT_VALUE(0);
  ::std::int32_t money CXX_DEFAULT_VALUE(0);
  ::std::int32_t temperature CXX_DEFAULT_VALUE(0);
  ::rust::citymap::Weather weather;
  ::rust::citymap::RCOIFstruct demand;
  ::std::int32_t budget_police CXX_DEFAULT_VALUE(0);
  ::std::int32_t budget_fire CXX_DEFAULT_VALUE(0);
  ::std::int32_t budget_post CXX_DEFAULT_VALUE(0);
  ::std::int32_t budget_education CXX_DEFAULT_VALUE(0);
  double tax_residential CXX_DEFAULT_VALUE(0);
  double tax_commercial CXX_DEFAULT_VALUE(0);
  double tax_office CXX_DEFAULT_VALUE(0);
  double tax_industrial CXX_DEFAULT_VALUE(0);
  double tax_farm CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$SimulationSnapshot

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$BudgetSettings
#define CXXBRIDGE1_STRUCT_rust$citymap$BudgetSettings
struct BudgetSettings final {
  ::std::int32_t police CXX_DEFAULT_VALUE(0);
  ::std::int32_t fire CXX_DEFAULT_VALUE(0);
  ::std::int32_t post CXX_DEFAULT_VALUE(0);
  ::std::int32_t education CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$BudgetSettings

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$TaxSettings
#define CXXBRIDGE1_STRUCT_rust$citymap$TaxSettings
struct TaxSettings final {
  double residential CXX_DEFAULT_VALUE(0);
  double commercial CXX_DEFAULT_VALUE(0);
  double office CXX_DEFAULT_VALUE(0);
  double industrial CXX_DEFAULT_VALUE(0);
  double farm CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$TaxSettings

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ResidentialTileState
#define CXXBRIDGE1_STRUCT_rust$citymap$ResidentialTileState
struct ResidentialTileState final {
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t residents CXX_DEFAULT_VALUE(0);
  ::std::int32_t maximum_capacity CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::std::int32_t> ages;
  ::rust::Vec<::rust::String> genders;
  ::rust::Vec<::std::int32_t> work_place_kinds;
  ::rust::Vec<::std::int32_t> work_place_serial_numbers;
  ::rust::Vec<::std::int32_t> school_kinds;
  ::rust::Vec<::std::int32_t> school_serial_numbers;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ResidentialTileState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$WorkPlaceTileState
#define CXXBRIDGE1_STRUCT_rust$citymap$WorkPlaceTileState
struct WorkPlaceTileState final {
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t kind CXX_DEFAULT_VALUE(0);
  ::std::int32_t serial_number CXX_DEFAULT_VALUE(0);
  ::std::int32_t maximum_capacity CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$WorkPlaceTileState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$SchoolTileState
#define CXXBRIDGE1_STRUCT_rust$citymap$SchoolTileState
struct SchoolTileState final {
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t kind CXX_DEFAULT_VALUE(0);
  ::std::int32_t serial_number CXX_DEFAULT_VALUE(0);
  ::std::int32_t maximum_capacity CXX_DEFAULT_VALUE(0);
  ::std::int32_t students CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$SchoolTileState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$DemandTileState
#define CXXBRIDGE1_STRUCT_rust$citymap$DemandTileState
struct DemandTileState final {
  ::std::int32_t land_price CXX_DEFAULT_VALUE(0);
  ::std::int32_t crime_rate CXX_DEFAULT_VALUE(0);
  ::std::int32_t education_rate CXX_DEFAULT_VALUE(0);
  ::std::int32_t noise_rate CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$DemandTileState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$TileRateState
#define CXXBRIDGE1_STRUCT_rust$citymap$TileRateState
struct TileRateState final {
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t land_price CXX_DEFAULT_VALUE(0);
  ::std::int32_t crime_rate CXX_DEFAULT_VALUE(0);
  ::std::int32_t education_rate CXX_DEFAULT_VALUE(0);
  ::std::int32_t noise_rate CXX_DEFAULT_VALUE(0);
  ::std::int32_t happiness_rate CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$TileRateState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$RateEffect
#define CXXBRIDGE1_STRUCT_rust$citymap$RateEffect
struct RateEffect final {
  ::std::int32_t rate_kind CXX_DEFAULT_VALUE(0);
  ::std::int32_t influence CXX_DEFAULT_VALUE(0);
  ::std::int32_t range CXX_DEFAULT_VALUE(0);
  ::std::int32_t origin_x CXX_DEFAULT_VALUE(0);
  ::std::int32_t origin_y CXX_DEFAULT_VALUE(0);
  bool will_be_deleted CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$RateEffect

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$SpecialDemandState
#define CXXBRIDGE1_STRUCT_rust$citymap$SpecialDemandState
struct SpecialDemandState final {
  ::std::int32_t residential CXX_DEFAULT_VALUE(0);
  ::std::int32_t commercial CXX_DEFAULT_VALUE(0);
  ::std::int32_t office CXX_DEFAULT_VALUE(0);
  ::std::int32_t industrial CXX_DEFAULT_VALUE(0);
  ::std::int32_t farm CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$SpecialDemandState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$SimulationObjectState
#define CXXBRIDGE1_STRUCT_rust$citymap$SimulationObjectState
struct SimulationObjectState final {
  ::std::int32_t object_id CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::std::int32_t> category_ids;
  ::std::int64_t monthly_maintenance_police CXX_DEFAULT_VALUE(0);
  ::std::int64_t monthly_maintenance_fire CXX_DEFAULT_VALUE(0);
  ::std::int64_t monthly_maintenance_post CXX_DEFAULT_VALUE(0);
  ::std::int64_t monthly_maintenance_education CXX_DEFAULT_VALUE(0);
  bool has_monthly_maintenance_police CXX_DEFAULT_VALUE(false);
  bool has_monthly_maintenance_fire CXX_DEFAULT_VALUE(false);
  bool has_monthly_maintenance_post CXX_DEFAULT_VALUE(false);
  bool has_monthly_maintenance_education CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$SimulationObjectState

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$SimulationUpdate
#define CXXBRIDGE1_STRUCT_rust$citymap$SimulationUpdate
struct SimulationUpdate final {
  ::std::int32_t consumed_minutes CXX_DEFAULT_VALUE(0);
  ::rust::citymap::SimulationSnapshot snapshot;
  ::rust::Vec<::rust::citymap::ResidentialTileState> residential_tiles;
  ::rust::Vec<::rust::citymap::WorkPlaceTileState> work_place_tiles;
  ::rust::Vec<::rust::citymap::SchoolTileState> school_tiles;
  ::rust::Vec<::rust::citymap::ZoneBuilding> zone_buildings;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$SimulationUpdate

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedObjectData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedObjectData
struct LoadedObjectData final {
  ::std::int32_t id CXX_DEFAULT_VALUE(0);
  ::rust::String addon_name;
  ::rust::String original_name;
  ::rust::String type_name;
  ::rust::String direction_name;
  ::std::int32_t origin_x CXX_DEFAULT_VALUE(0);
  ::std::int32_t origin_y CXX_DEFAULT_VALUE(0);
  bool visible CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedObjectData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedTileObjectData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedTileObjectData
struct LoadedTileObjectData final {
  ::std::int32_t object_id CXX_DEFAULT_VALUE(0);
  ::std::int32_t relative_x CXX_DEFAULT_VALUE(0);
  ::std::int32_t relative_y CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedTileObjectData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedRateData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedRateData
struct LoadedRateData final {
  ::rust::String name;
  ::std::int32_t value CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedRateData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedWorkPlaceData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedWorkPlaceData
struct LoadedWorkPlaceData final {
  ::std::int32_t kind CXX_DEFAULT_VALUE(0);
  ::std::int32_t serial_number CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedWorkPlaceData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedSchoolData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedSchoolData
struct LoadedSchoolData final {
  ::std::int32_t kind CXX_DEFAULT_VALUE(0);
  ::std::int32_t serial_number CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedSchoolData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedTileData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedTileData
struct LoadedTileData final {
  ::std::int32_t residents CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_commercial CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_office CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_industrial CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_farm CXX_DEFAULT_VALUE(0);
  ::std::int32_t workers_public CXX_DEFAULT_VALUE(0);
  ::std::int32_t students CXX_DEFAULT_VALUE(0);
  ::std::int32_t reservation CXX_DEFAULT_VALUE(0);
  ::rust::String original_name;
  ::rust::Vec<::std::int32_t> ages;
  ::rust::Vec<::rust::String> genders;
  ::rust::Vec<::rust::citymap::LoadedTileObjectData> objects;
  ::rust::Vec<::rust::citymap::LoadedRateData> rates;
  ::rust::Vec<::rust::citymap::LoadedWorkPlaceData> work_places;
  ::rust::Vec<::rust::citymap::LoadedSchoolData> schools;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedTileData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadedCityData
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadedCityData
struct LoadedCityData final {
  ::rust::String addon_set_name;
  ::std::int32_t map_width CXX_DEFAULT_VALUE(0);
  ::std::int32_t map_height CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::rust::citymap::LoadedObjectData> objects;
  ::rust::Vec<::rust::citymap::LoadedTileData> tiles;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadedCityData

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$LoadCityResult
#define CXXBRIDGE1_STRUCT_rust$citymap$LoadCityResult
struct LoadCityResult final {
  bool success CXX_DEFAULT_VALUE(false);
  ::rust::String error_message;
  ::rust::citymap::LoadedCityData city;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$LoadCityResult

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$BuildTile
#define CXXBRIDGE1_STRUCT_rust$citymap$BuildTile
struct BuildTile final {
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  bool has_road CXX_DEFAULT_VALUE(false);
  bool has_structure CXX_DEFAULT_VALUE(false);
  bool has_connectable CXX_DEFAULT_VALUE(false);
  bool has_nonconnectable_structure CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$BuildTile

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$BuildOption
#define CXXBRIDGE1_STRUCT_rust$citymap$BuildOption
struct BuildOption final {
  ::std::int32_t direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t width CXX_DEFAULT_VALUE(0);
  ::std::int32_t height CXX_DEFAULT_VALUE(0);
  bool available CXX_DEFAULT_VALUE(false);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$BuildOption

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$BuildRequest
#define CXXBRIDGE1_STRUCT_rust$citymap$BuildRequest
struct BuildRequest final {
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t map_width CXX_DEFAULT_VALUE(0);
  ::std::int32_t map_height CXX_DEFAULT_VALUE(0);
  bool connectable CXX_DEFAULT_VALUE(false);
  bool put_type CXX_DEFAULT_VALUE(false);
  bool crossable CXX_DEFAULT_VALUE(false);
  ::std::int32_t selected_direction CXX_DEFAULT_VALUE(0);
  ::std::uint32_t build_limit CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::std::int32_t> live_object_ids;
  ::rust::Vec<::rust::citymap::BuildTile> tiles;
  ::rust::Vec<::rust::citymap::BuildOption> options;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$BuildRequest

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$BuildPlacement
#define CXXBRIDGE1_STRUCT_rust$citymap$BuildPlacement
struct BuildPlacement final {
  ::std::int32_t direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t width CXX_DEFAULT_VALUE(0);
  ::std::int32_t height CXX_DEFAULT_VALUE(0);
  ::std::int32_t facing_x CXX_DEFAULT_VALUE(0);
  ::std::int32_t facing_y CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$BuildPlacement

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$BuildDecision
#define CXXBRIDGE1_STRUCT_rust$citymap$BuildDecision
struct BuildDecision final {
  bool allowed CXX_DEFAULT_VALUE(false);
  ::rust::citymap::BuildPlacement placement;
  ::rust::Vec<::rust::citymap::BuildPlacement> candidates;
  ::std::int32_t error_code CXX_DEFAULT_VALUE(0);
  ::rust::String error_message;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$BuildDecision

#ifndef CXXBRIDGE1_ENUM_rust$citymap$ZoneKind
#define CXXBRIDGE1_ENUM_rust$citymap$ZoneKind
enum class ZoneKind : ::std::int32_t {
  None = -1,
  LowResidential = 0,
  LowCommercial = 1,
  Office = 2,
  Industrial = 3,
  Farm = 4,
  HighResidential = 6,
  HighCommercial = 7,
};
#endif // CXXBRIDGE1_ENUM_rust$citymap$ZoneKind

#ifndef CXXBRIDGE1_ENUM_rust$citymap$DistrictKind
#define CXXBRIDGE1_ENUM_rust$citymap$DistrictKind
enum class DistrictKind : ::std::uint8_t {
  None = 0,
  Residential = 1,
  Commercial = 2,
  Office = 3,
  Industrial = 4,
  Farm = 5,
  Public = 6,
};
#endif // CXXBRIDGE1_ENUM_rust$citymap$DistrictKind

#ifndef CXXBRIDGE1_ENUM_rust$citymap$NoiseBand
#define CXXBRIDGE1_ENUM_rust$citymap$NoiseBand
enum class NoiseBand : ::std::uint8_t {
  AtMostMinus50 = 0,
  Minus49ToMinus1 = 1,
  Zero = 2,
  OneTo30 = 3,
  From31To60 = 4,
  AtLeast61 = 5,
};
#endif // CXXBRIDGE1_ENUM_rust$citymap$NoiseBand

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ZoneAddon
#define CXXBRIDGE1_STRUCT_rust$citymap$ZoneAddon
struct ZoneAddon final {
  ::rust::String addon_id;
  ::rust::Vec<::std::int32_t> categories;
  ::rust::Vec<::rust::citymap::BuildOption> options;
  ::std::uint32_t build_limit CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::std::int32_t> live_object_ids;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ZoneAddon

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ZoningInputs
#define CXXBRIDGE1_STRUCT_rust$citymap$ZoningInputs
struct ZoningInputs final {
  ::std::int32_t last_object_id CXX_DEFAULT_VALUE(0);
  ::rust::Vec<::rust::citymap::BuildTile> tiles;
  ::rust::Vec<::rust::citymap::ZoneAddon> addons;

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ZoningInputs

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$ZoneBuilding
#define CXXBRIDGE1_STRUCT_rust$citymap$ZoneBuilding
struct ZoneBuilding final {
  ::std::int32_t object_id CXX_DEFAULT_VALUE(0);
  ::rust::String addon_id;
  ::std::int32_t direction CXX_DEFAULT_VALUE(0);
  ::std::int32_t x CXX_DEFAULT_VALUE(0);
  ::std::int32_t y CXX_DEFAULT_VALUE(0);
  ::std::int32_t width CXX_DEFAULT_VALUE(0);
  ::std::int32_t height CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$ZoneBuilding

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$CityStatistics
#define CXXBRIDGE1_STRUCT_rust$citymap$CityStatistics
struct CityStatistics final {
  ::std::int32_t population CXX_DEFAULT_VALUE(0);
  ::std::int32_t male_population CXX_DEFAULT_VALUE(0);
  ::std::int32_t female_population CXX_DEFAULT_VALUE(0);
  ::std::int32_t money CXX_DEFAULT_VALUE(0);
  ::std::int32_t approval CXX_DEFAULT_VALUE(0);
  ::std::int64_t commercial_workers CXX_DEFAULT_VALUE(0);
  ::std::int64_t office_workers CXX_DEFAULT_VALUE(0);
  ::std::int64_t industrial_workers CXX_DEFAULT_VALUE(0);
  ::std::int64_t farm_workers CXX_DEFAULT_VALUE(0);

  bool operator==(CityStatistics const &) const noexcept;
  bool operator!=(CityStatistics const &) const noexcept;
  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$CityStatistics

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$MonthlyCityRecord
#define CXXBRIDGE1_STRUCT_rust$citymap$MonthlyCityRecord
struct MonthlyCityRecord final {
  ::std::int32_t year CXX_DEFAULT_VALUE(0);
  ::std::int32_t month CXX_DEFAULT_VALUE(0);
  ::rust::citymap::CityStatistics statistics;

  bool operator==(MonthlyCityRecord const &) const noexcept;
  bool operator!=(MonthlyCityRecord const &) const noexcept;
  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$MonthlyCityRecord

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$CityInformation
#define CXXBRIDGE1_STRUCT_rust$citymap$CityInformation
struct CityInformation final {
  ::rust::String city_name;
  ::rust::String mayor_name;
  ::rust::citymap::CityStatistics statistics;
  ::std::int64_t public_workers CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$CityInformation

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$AutosaveEntry
#define CXXBRIDGE1_STRUCT_rust$citymap$AutosaveEntry
struct AutosaveEntry final {
  ::rust::String filename;
  ::rust::String game_time;
  ::std::int64_t modified_unix_seconds CXX_DEFAULT_VALUE(0);

  using IsRelocatable = ::std::true_type;
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$AutosaveEntry

#ifndef CXXBRIDGE1_STRUCT_rust$citymap$RustCityMap
#define CXXBRIDGE1_STRUCT_rust$citymap$RustCityMap
struct RustCityMap final : public ::rust::Opaque {
  ::rust::citymap::ZoneKind zone_at(::std::int32_t x, ::std::int32_t y) const noexcept;
  ::rust::citymap::DistrictKind district_at(::std::int32_t x, ::std::int32_t y, ::rust::Slice<::std::uint64_t const> object_categories) const noexcept;
  bool set_zone(::rust::citymap::BuildTile tile, ::rust::citymap::ZoneKind zone) noexcept;
  bool will_run_zoning(::std::int32_t minutes_delta) const noexcept;
  ::rust::citymap::ConnectableNetworkAnalysis rebuild_connectable_network(::rust::Vec<::rust::citymap::ConnectableNetworkNode> nodes) noexcept;
  void upsert_connectable_node(::rust::citymap::ConnectableNetworkNode node) noexcept;
  bool connect_connectable_nodes(::rust::citymap::ConnectableNetworkEdge edge) noexcept;
  bool remove_connectable_node(::std::int32_t object_id) noexcept;
  ::rust::Vec<::std::int32_t> take_unfinished_isolated_connectable_ids() noexcept;
  ::rust::citymap::LoadCityResult load_city_map(::rust::String path) noexcept;
  bool commit_loaded_city_map() noexcept;
  void use_monthly_autosave(bool enabled) noexcept;
  ::std::int32_t simulation_step_minutes(::std::int32_t minutes) const noexcept;
  bool autosave_pending() const noexcept;
  void finish_monthly_autosave(::rust::String sync_error) noexcept;
  ::rust::String take_autosave_status() noexcept;
  void clear_objects() noexcept;
  void add_object(::std::int32_t id, ::rust::String addon_en, ::rust::String orig_name, ::rust::String type_id, ::rust::String dir_id, ::std::int32_t x, ::std::int32_t y, bool visible) noexcept;
  void set_tile_basic(::std::int32_t x, ::std::int32_t y, ::std::int32_t residents, ::std::int32_t students, ::rust::String orig_name) noexcept;
  void add_tile_object_ref(::std::int32_t x, ::std::int32_t y, ::std::int32_t obj_id, ::std::int32_t rel_x, ::std::int32_t rel_y, bool visible) noexcept;
  void set_tile_stats(::std::int32_t x, ::std::int32_t y, ::rust::Vec<::std::int32_t> ages, ::rust::Vec<::rust::String> genders) noexcept;
  void add_tile_rate(::std::int32_t x, ::std::int32_t y, ::rust::String key, ::std::int32_t value) noexcept;
  ::rust::Vec<::rust::citymap::TileRateState> update_rates(::std::int32_t width, ::std::int32_t height, ::rust::Vec<::rust::citymap::TileRateState> tiles, ::rust::Vec<::rust::citymap::RateEffect> effects) noexcept;
  void add_tile_work_place(::std::int32_t x, ::std::int32_t y, ::std::int32_t kind, ::std::int32_t serial_number) noexcept;
  void add_tile_school(::std::int32_t x, ::std::int32_t y, ::std::int32_t kind, ::std::int32_t serial_number) noexcept;
  ::rust::citymap::SimulationSnapshot simulation_snapshot() const noexcept;
  ::rust::citymap::CitySettings city_settings() const noexcept;
  ::rust::String update_city_settings(::rust::citymap::CitySettings settings) noexcept;
  ::std::int32_t consume_elapsed_time(::std::uint64_t elapsed_ns) noexcept;
  void toggle_simulation_pause() noexcept;
  void cycle_simulation_speed() noexcept;
  ::rust::citymap::CityInformation city_information(::rust::Slice<::rust::citymap::ResidentialTileState const> residential_tiles, ::rust::Slice<::rust::citymap::WorkPlaceTileState const> work_place_tiles, ::rust::Slice<::rust::citymap::DemandTileState const> demand_tiles) const noexcept;
  ::std::uint64_t monthly_history_revision() const noexcept;
  ::rust::Vec<::rust::citymap::MonthlyCityRecord> monthly_history() const noexcept;
  ::rust::citymap::SimulationSnapshot set_finance_settings(::rust::citymap::BudgetSettings budget, ::rust::citymap::TaxSettings tax) noexcept;
  void charge_construction_cost() noexcept;
  bool will_run_daily_update(::std::int32_t minutes_delta) const noexcept;
  ::rust::citymap::SimulationUpdate update_world(::std::int32_t minutes_delta, ::rust::Vec<::rust::citymap::ResidentialTileState> residential_tiles, ::rust::Vec<::rust::citymap::WorkPlaceTileState> work_place_tiles, ::rust::Vec<::rust::citymap::SchoolTileState> school_tiles, ::rust::Vec<::rust::citymap::DemandTileState> demand_tiles, ::rust::citymap::SpecialDemandState special_demand, ::rust::Vec<::rust::citymap::SimulationObjectState> simulation_objects, ::rust::citymap::ZoningInputs zoning) noexcept;
  void set_save_version(::std::int32_t version) noexcept;
  void set_new_city_metadata(::rust::String city_name, ::rust::String addon_set_name) noexcept;
  void bulk_set_tiles(::rust::Slice<::rust::citymap::RawTileData const> data, ::std::int32_t width, ::std::int32_t height) noexcept;
  bool save_to_file(::rust::String path) const noexcept;
  ::rust::String save_to_file_with_error(::rust::String path) const noexcept;
  ~RustCityMap() = delete;

private:
  friend ::rust::layout;
  struct layout {
    static ::std::size_t size() noexcept;
    static ::std::size_t align() noexcept;
  };
};
#endif // CXXBRIDGE1_STRUCT_rust$citymap$RustCityMap

::rust::citymap::NoiseBand noise_band(::std::int32_t noise_rate) noexcept;

::std::int32_t tile_happiness(::rust::citymap::DemandTileState const &tile) noexcept;

::rust::Box<::rust::citymap::RustCityMap> new_city_map() noexcept;

::rust::citymap::BuildDecision plan_build(::rust::citymap::BuildRequest request) noexcept;

::rust::citymap::ConnectableConnectionDecision plan_connectable_connection(::rust::citymap::ConnectableConnectionRequest request) noexcept;

::rust::citymap::ConnectableRemovalDecision plan_connectable_removal(::std::int32_t current_direction, ::std::int32_t removed_direction) noexcept;

bool connectable_categories_can_connect(::rust::Slice<::std::int32_t const> left, ::rust::Slice<::std::int32_t const> right) noexcept;

bool connectable_categories_match(::rust::Slice<::std::int32_t const> left, ::rust::Slice<::std::int32_t const> right, ::std::int32_t hint) noexcept;

::std::int32_t connectable_crossing_type(::std::int32_t first, ::std::int32_t second) noexcept;

::rust::citymap::ConnectableNetworkAnalysis analyze_connectable_network(::rust::Vec<::rust::citymap::ConnectableNetworkNode> nodes, ::rust::Vec<::rust::citymap::ConnectableNetworkEdge> edges) noexcept;

bool monthly_autosave_enabled() noexcept;

::std::int32_t display_font() noexcept;

bool set_display_font(::std::int32_t value) noexcept;

::rust::String set_monthly_autosave_enabled(bool enabled) noexcept;

::rust::String autosave_directory() noexcept;

::rust::Vec<::rust::citymap::AutosaveEntry> autosave_files() noexcept;
} // namespace citymap
} // namespace rust

#ifdef __clang__
#pragma clang diagnostic pop
#endif // __clang__
