#pragma once
#include <array>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <format>

/// \file coordinate.hpp
/// \brief The coordinate<d> class: a point in d-dimensional integer space.

/// \brief A point (or a vector of extents or offsets) in d-dimensional integer space.
///
/// Entries are `long long`. Comparison is *componentwise*, which makes `<` a
/// strict **partial** order: `p < q` holds only if every component of `p` is
/// strictly less than the corresponding component of `q`. For d>1 two
/// coordinates can therefore be incomparable, and `!(p < q)` does not imply
/// `p >= q`.
///
/// \code
/// coordinate<2> p{6, 9};
/// p.shift({1, 0});     // (7,9)
/// p.divide({2, 1});    // (3,9)
/// p.multiple({1, 3});  // (6,27)
/// \endcode
///
/// **Formatting.** A coordinate can be printed with `std::format` / `std::print`:
/// `std::format("{}", coordinate<2>{6,9})` gives `"(6,9)"`, and a standard integer
/// format spec applies to each component: `"{:03}"` gives `"(006,009)"`.
///
/// \tparam d the dimension (number of components)
template <std::size_t d>
class coordinate {
public:
  /// Type of each component.
  using value_type = long long;

  /// The origin: all components zero.
  coordinate() { data_.fill(0); }
  /// All components equal to `v`.
  explicit coordinate(value_type v) { data_.fill(v); }
  /// Components from a braced list, e.g. `coordinate<3>{1,2,3}`.
  /// Missing values are 0; surplus values are ignored.
  coordinate(std::initializer_list<value_type> init) {
    data_.fill(0);
    std::size_t i = 0;
    for (auto v : init) if (i < d) data_[i++] = v;
  }

  /// The dimension `d`.
  static constexpr std::size_t dimension() { return d; }
  /// Component `i` (0-based, not bounds checked).
  value_type& operator[](std::size_t i) { return data_[i]; }
  /// \copydoc operator[](std::size_t)
  const value_type& operator[](std::size_t i) const { return data_[i]; }

  /// Product of all components (the number of points in a box of this extent).
  value_type product() const {
    value_type r = 1;
    for (auto v : data_) r *= v;
    return r;
  }

  /// \name Componentwise operations
  /// Each returns a new coordinate; `*this` is unchanged.
  /// @{

  /// Add `s` componentwise: `p.shift({1,0})`.
  coordinate shift(const coordinate& s) const {
    coordinate r;
    for (std::size_t i = 0; i < d; ++i) r.data_[i] = data_[i] + s.data_[i];
    return r;
  }
  /// Multiply componentwise by `m`: `p.multiple({1,3})`.
  coordinate multiple(const coordinate& m) const {
    coordinate r;
    for (std::size_t i = 0; i < d; ++i) r.data_[i] = data_[i] * m.data_[i];
    return r;
  }
  /// Integer division (truncating toward zero) by `q` in each component: `p.divide({2,1})`.
  /// \throws std::invalid_argument if any component of `q` is zero.
  coordinate divide(const coordinate& q) const {
    coordinate r;
    for (std::size_t i = 0; i < d; ++i) {
      if (q.data_[i] == 0) throw std::invalid_argument("division by zero");
      r.data_[i] = data_[i] / q.data_[i];
    }
    return r;
  }
  /// @}

  /// Equal in every component.
  bool operator==(const coordinate& o) const { return data_ == o.data_; }
  /// Differs in at least one component.
  bool operator!=(const coordinate& o) const { return !(*this == o); }

  /// Strict partial order: `p < q` iff **every** component is strictly less.
  /// Note that `!(p<q)` does not imply `p>=q`.
  bool operator<(const coordinate& q) const {
    for (std::size_t i = 0; i < d; ++i)
      if (!(data_[i] < q.data_[i])) return false;
    return true;
  }
  /// `q < *this`: every component strictly greater.
  bool operator>(const coordinate& q) const { return q < *this; }
  /// Componentwise: every component `>=`.
  bool operator>=(const coordinate& q) const {
    for (std::size_t i = 0; i < d; ++i)
      if (!(data_[i] >= q.data_[i])) return false;
    return true;
  }
  /// Componentwise: every component `<=`.
  bool operator<=(const coordinate& q) const { return q >= *this; }

private:
  std::array<value_type, d> data_;
};

// `std::format` / `std::print` support for coordinate<d> (documented in the
// coordinate class description; hidden from Doxygen, which cannot scope it).
/// \cond
template <std::size_t d>
struct std::formatter<coordinate<d>> {
  std::formatter<long long> element;

  constexpr auto parse(std::format_parse_context& ctx) { return element.parse(ctx); }

  template <typename Out>
  auto format(const coordinate<d>& c, std::basic_format_context<Out, char>& ctx) const {
    auto out = ctx.out();
    *out++ = '(';
    for (std::size_t i = 0; i < d; ++i) {
      if (i) *out++ = ',';
      ctx.advance_to(out);
      out = element.format(c[i], ctx);
    }
    *out++ = ')';
    return out;
  }
};
/// \endcond
