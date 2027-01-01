#pragma once
#include <stdexcept>
#include <string>
#include "coordinate.hpp"

/// \file operation.hpp
/// \brief The operation<d> class: a named componentwise operation with its operand.

/// \brief A componentwise operation on coordinates and domains, e.g. "shift by (1,0)".
///
/// An operation is a name plus an operand (the *operate amount*, a coordinate).
/// It is applied with coordinate::operate() and domain::operate(). The known names are
///
/// | name         | effect on a coordinate `p`, for amount `a`         |
/// |--------------|----------------------------------------------------|
/// | `"shift"`    | `p + a`, componentwise                             |
/// | `"multiple"` | `p * a`, componentwise                             |
/// | `"divide"`   | `p / a`, componentwise integer division, truncating toward zero |
///
/// Applied to a domain, the operation is applied to both corners.
///
/// \code
/// coordinate<2> p{6, 9};
/// p.operate(operation<2>("shift",    {1, 0}));   // (7,9)
/// p.operate(operation<2>("divide",   {2, 1}));   // (3,9)
/// p.operate(operation<2>("multiple", {1, 3}));   // (6,27)
///
/// operation shift_right("shift", coordinate<2>{1, 0});   // d deduced from the amount
/// domain<2>({0,0}, {4,4}).operate(shift_right);          // [1,5) x [0,4)
/// \endcode
///
/// \tparam d the dimension
template <std::size_t d>
class operation {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// \brief The operation called `name` with operand `amount`.
  /// \throws std::invalid_argument if `name` is not one of "shift", "multiple",
  ///         "divide", or if `name` is "divide" and a component of `amount` is zero.
  operation(const std::string& name, const coord& amount)
      : name_(name), amount_(amount) {
    if (name == "shift") kind_ = kind::shift;
    else if (name == "multiple") kind_ = kind::multiple;
    else if (name == "divide") {
      kind_ = kind::divide;
      for (std::size_t i = 0; i < d; ++i)
        if (amount[i] == 0) throw std::invalid_argument("divide: division by zero");
    } else {
      throw std::invalid_argument("unknown operation '" + name + "'");
    }
  }

  /// The name the operation was made with.
  const std::string& name() const { return name_; }
  /// The operand.
  const coord& amount() const { return amount_; }

  /// Apply the operation to a coordinate; coordinate::operate calls this.
  coord apply(const coord& p) const {
    coord r;
    for (std::size_t i = 0; i < d; ++i) {
      switch (kind_) {
        case kind::shift:    r[i] = p[i] + amount_[i]; break;
        case kind::multiple: r[i] = p[i] * amount_[i]; break;
        case kind::divide:   r[i] = p[i] / amount_[i]; break;
      }
    }
    return r;
  }

private:
  enum class kind { shift, multiple, divide };
  std::string name_;
  coord amount_;
  kind kind_;
};

/// \cond
// Deduce d from the amount: operation("shift", coordinate<2>{1,0}).
template <std::size_t d>
operation(const char*, coordinate<d>) -> operation<d>;
template <std::size_t d>
operation(std::string, coordinate<d>) -> operation<d>;
/// \endcond

template <std::size_t d>
coordinate<d> coordinate<d>::operate(const operation<d>& op) const {
  return op.apply(*this);
}
