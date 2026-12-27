#include <cmath>
#include <iostream>
#include <ranges>
#include <tuple>
#include <vector>

#include "filters.hpp"

namespace
{

void print_value_(const auto &val)
{
  std::cout << val << " ";
}

void print_slide_(const auto i, const std::ranges::range auto &val)
{
  std::cout << "slide " << i << ": ";

  for (const auto &elem : val) {
    print_value_(elem);
  }

  std::cout << '\n';
}

void print_zip_(const auto i, const auto &val)
{
  std::cout << "zip " << i << ": ";

  std::apply([](const auto &...elems) { (print_value_(elems), ...); }, val);

  std::cout << '\n';
}

void execute_pipeline(auto &pipeline)
{
  for (const auto [i, val] : pipeline | std::views::enumerate) {
    if constexpr (std::ranges::range<decltype(val)>) {
      print_slide_(i, val);
    } else if constexpr (requires { std::tuple_size<decltype(val)>::value; }) {
      print_zip_(i, val);
    } else {
      print_value_(val);
    }
  }

  std::cout << '\n';
}

template <class T>
std::vector<T> generate_test_data(const size_t size = 10U)
{
  std::vector<T> numbers;
  numbers.reserve(size);
  for (T i = static_cast<T>(1); i <= static_cast<T>(size); ++i) {
    numbers.push_back(i);
  }
  return numbers;
}

}  // namespace

int main()
{
  using NumbersType = float;

  const auto numbers = generate_test_data<NumbersType>();

  auto pipeline1 = numbers
                   | std::views::transform([](const NumbersType n) { return n * n; })
                   | std::views::drop(0)
                   | std::views::take(10);
  auto pipeline2 = numbers | std::views::drop(3) | std::views::take(10);
  auto pipeline3 = numbers | std::views::drop_while([](const NumbersType n) { return n <= 5; });
  auto pipeline4 = numbers | std::views::reverse;
  auto pipeline5 = numbers | std::views::filter([](const NumbersType n) { return n > 4; });
  auto pipeline6 =
    numbers | std::views::transform([](const NumbersType n) { return std::sqrt(n); });
  auto pipeline7  = numbers | std::views::take(4);
  auto pipeline8  = numbers | std::views::take_while([](const NumbersType n) { return n < 6; });
  auto pipeline10 = numbers | std::views::split(7) | std::views::join;
  auto pipeline11 = numbers | std::views::slide(4);
  auto pipeline12 = numbers | std::views::stride(3);
  auto pipeline13 = numbers | std::views::drop(2) | std::views::chunk(4);
  auto pipeline14 = std::views::zip(numbers, numbers | std::views::reverse);

  execute_pipeline(pipeline1);
  execute_pipeline(pipeline2);
  execute_pipeline(pipeline3);
  execute_pipeline(pipeline4);
  execute_pipeline(pipeline5);
  execute_pipeline(pipeline6);
  execute_pipeline(pipeline7);
  execute_pipeline(pipeline8);
  execute_pipeline(pipeline10);
  execute_pipeline(pipeline11);
  execute_pipeline(pipeline12);
  execute_pipeline(pipeline13);
  execute_pipeline(pipeline14);

  FIRFilter<float> filter = {0.25F, 0.5F, 0.3F};

  const auto filtered = filter.process(numbers);

  std::cout << "Input signal: ";
  execute_pipeline(numbers);

  std::cout << "Filtered signal: ";
  execute_pipeline(filtered);

  return 0;
}
