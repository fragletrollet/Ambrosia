// Objects in memory that starts as zeros. The original modules keep their data in memory that is cleared at
// power-on, and some of it relies on that: the chord oscillator never prepares its fifth voice, and could
// hang on whatever was in the memory before.
#pragma once
#include <cstddef>
#include <cstdlib>
#include <new>

namespace xxl {

template <class T> class Zeroed {
 public:
  explicit Zeroed(int count = 1) : count_(count), p_(static_cast<T*>(calloc(count, sizeof(T)))) {
    // every 64-bit system here gives memory on a 16-byte border, also where max_align_t is 8 (Mac with M1 and later)
    static_assert(sizeof(void*) == 8 && alignof(T) <= 16, "calloc is not enough");
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    if (!p_) throw std::bad_alloc();
#else
    if (!p_) abort();
#endif
    for (int i = 0; i < count_; ++i) new (p_ + i) T;
  }
  ~Zeroed() { for (int i = count_; i--;) p_[i].~T(); free(p_); }
  Zeroed(const Zeroed&) = delete;
  Zeroed& operator=(const Zeroed&) = delete;
  T& operator[](int i) { return p_[i]; }
  const T& operator[](int i) const { return p_[i]; }
  T* operator->() { return p_; }
  const T* operator->() const { return p_; }
  T& operator*() { return *p_; }

 private:
  const int count_;
  T* const p_;
};

}  // namespace xxl
