#pragma once

#include <initializer_list>
#include <numeric>
#include <ranges>
#include <vector>

template <class InputType>
class FIRFilter
{
public:
  FIRFilter(std::initializer_list<InputType> coeffs) : coeffs_(coeffs) {}

  auto process(std::span<const InputType> input_data) const
  {
    using namespace std::views;

    return input_data
           | slide(coeffs_.size())
           | transform([this](auto window) {
               return std::inner_product(
                 window.begin(), window.end(), coeffs_.rbegin(), InputType{});
             })
           | std::ranges::to<std::vector<InputType>>();
  }

private:
  std::vector<InputType> coeffs_;
};
