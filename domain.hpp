#pragma once
#include "coordinate.hpp"

/// \file domain.hpp
/// \brief The domain<d> class: a d-dimensional box of integer points.

/// \brief The box of all points `p` with `P <= p < Q` (componentwise).
///
/// The lower corner `P` is inclusive, the upper corner `Q` exclusive. A domain
/// whose extent is zero (or negative) in some dimension is *empty*; all empty
/// domains compare equal.
///
/// The coordinate operations shift / multiple / divide apply to a domain by
/// applying them to both corners.
///
/// \code
/// domain<2> D({0,0}, {4,4});
/// domain<2> I = D.intersect(D.shift({1,2}));   // [1,4) x [2,4)
/// \endcode
///
/// \tparam d the dimension
template <std::size_t d>
class domain {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// The empty domain at the origin.
  domain() = default;
  /// The domain `P <= p < Q`.
  domain(const coord& P, const coord& Q) : lo_(P), hi_(Q) {}

  /// The lower corner `P` (inclusive).
  const coord& first() const { return lo_; }
  /// The upper corner `Q` (exclusive).
  const coord& last() const { return hi_; }

  /// Whether `p >= P` and `p < Q`.
  bool contains(const coord& p) const { return p >= lo_ && p < hi_; }

  /// Number of points per dimension (0 where the box is empty in that dimension).
  coord extent() const {
    coord e;
    for (std::size_t i = 0; i < d; ++i)
      e[i] = hi_[i] > lo_[i] ? hi_[i] - lo_[i] : 0;
    return e;
  }
  /// Total number of points in the domain.
  long long size() const { return extent().product(); }
  /// Whether the domain contains no points.
  bool empty() const { return size() == 0; }

  /// \name Operations
  /// Each applies the coordinate operation to both corners `P` and `Q` and
  /// returns a new domain. See coordinate::shift, coordinate::multiple and
  /// coordinate::divide.
  /// @{

  /// Translate by `s`: the domain from `P.shift(s)` to `Q.shift(s)`.
  domain shift(const coord& s) const { return domain(lo_.shift(s), hi_.shift(s)); }
  /// Scale by `m`: the domain from `P.multiple(m)` to `Q.multiple(m)`.
  domain multiple(const coord& m) const { return domain(lo_.multiple(m), hi_.multiple(m)); }
  /// Divide by `q`: the domain from `P.divide(q)` to `Q.divide(q)`.
  /// \throws std::invalid_argument if a component of `q` is zero.
  domain divide(const coord& q) const { return domain(lo_.divide(q), hi_.divide(q)); }
  /// @}

  /// \brief The intersection of two domains: the points contained in both.
  ///
  /// Componentwise, from the larger of the lower corners to the smaller of the
  /// upper corners. The result is empty when the domains do not overlap, which
  /// includes the case of domains that merely touch (the upper corner is exclusive).
  domain intersect(const domain& o) const {
    coord lo, hi;
    for (std::size_t i = 0; i < d; ++i) {
      lo[i] = lo_[i] > o.lo_[i] ? lo_[i] : o.lo_[i];
      hi[i] = hi_[i] < o.hi_[i] ? hi_[i] : o.hi_[i];
    }
    return domain(lo, hi);
  }
  /// \brief The union of two domains: the smallest domain enclosing both.
  ///
  /// Componentwise, from the smaller of the lower corners to the larger of the
  /// upper corners. This is the bounding box, so it can contain points that are
  /// in neither operand (for example when one domain is shifted diagonally).
  /// An empty operand contributes nothing: the union with an empty domain is
  /// the other domain. (`union` is a C++ keyword, hence the name.)
  ///
  /// \code
  /// domain<2> d({0,0}, {4,4});
  /// domain<2> u = d.unite(d.shift({1,2}));   // [0,5) x [0,6)
  /// \endcode
  domain unite(const domain& o) const {
    if (empty()) return o;
    if (o.empty()) return *this;
    coord lo, hi;
    for (std::size_t i = 0; i < d; ++i) {
      lo[i] = lo_[i] < o.lo_[i] ? lo_[i] : o.lo_[i];
      hi[i] = hi_[i] > o.hi_[i] ? hi_[i] : o.hi_[i];
    }
    return domain(lo, hi);
  }
  /// Same as unite().
  domain operator|(const domain& o) const { return unite(o); }

  /// Same as intersect().
  domain operator&(const domain& o) const { return intersect(o); }

  /// Same set of points: equal corners, or both domains empty.
  bool operator==(const domain& o) const {
    return (empty() && o.empty()) || (lo_ == o.lo_ && hi_ == o.hi_);
  }

  /// Call `f(coord)` for every point in the domain, last index fastest.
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
