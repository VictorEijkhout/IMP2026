#pragma once
#include "coordinate.hpp"

// The box of all p with P <= p < Q (componentwise).
template <std::size_t d>
class domain {
public:
  using coord = coordinate<d>;

  domain() = default;
  domain(const coord& P, const coord& Q) : lo_(P), hi_(Q) {}

  const coord& first() const { return lo_; }  // P (inclusive)
  const coord& last() const { return hi_; }   // Q (exclusive)

  bool contains(const coord& p) const { return p >= lo_ && p < hi_; }

  // Extent per dimension (0 where the box is empty in that dimension).
  coord extent() const {
    coord e;
    for (std::size_t i = 0; i < d; ++i)
      e[i] = hi_[i] > lo_[i] ? hi_[i] - lo_[i] : 0;
    return e;
  }
  long long size() const { return extent().product(); }
  bool empty() const { return size() == 0; }

  // Apply the coordinate operation to both corners P and Q.
  domain shift(const coord& s) const { return domain(lo_.shift(s), hi_.shift(s)); }
  domain multiple(const coord& m) const { return domain(lo_.multiple(m), hi_.multiple(m)); }
  domain divide(const coord& q) const { return domain(lo_.divide(q), hi_.divide(q)); }

  // The intersection of two domains: the points contained in both.
  // Componentwise, the larger of the lower corners to the smaller of the upper
  // corners. The result is empty (size()==0) when the domains do not overlap.
  domain intersect(const domain& o) const {
    coord lo, hi;
    for (std::size_t i = 0; i < d; ++i) {
      lo[i] = lo_[i] > o.lo_[i] ? lo_[i] : o.lo_[i];
      hi[i] = hi_[i] < o.hi_[i] ? hi_[i] : o.hi_[i];
    }
    return domain(lo, hi);
  }
  domain operator&(const domain& o) const { return intersect(o); }

  bool operator==(const domain& o) const {
    return (empty() && o.empty()) || (lo_ == o.lo_ && hi_ == o.hi_);
  }

  // Call f(coord) for every point in the domain, last index fastest.
  template <typename F>
  void for_each(F&& f) const {
    if (empty()) return;
    coord p = lo_;
    while (true) {
      f(p);
      std::size_t i = d;
      while (i-- > 0) {
        if (++p[i] < hi_[i]) break;
        p[i] = lo_[i];
        if (i == 0) return;
      }
    }
  }

private:
  coord lo_, hi_;
};
