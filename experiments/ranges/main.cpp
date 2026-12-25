#include <iostream>
#include <ranges>
#include <vector>

namespace
{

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

void execute_pipeline(auto &pipeline)
{
  for (const auto val : pipeline) {
    std::cout << val << " ";
  }
  std::cout << std::endl;
}

}  // namespace

int main()
{
  using NumbersType = int;

  const auto numbers = generate_test_data<NumbersType>();

  auto pipeline1 = numbers
                   | std::views::transform([](const NumbersType n) { return n * n; })
                   | std::views::drop(0)
                   | std::views::take(10);

  auto pipeline2 = numbers | std::views::drop(3) | std::views::take(10);

  auto pipeline3 = numbers | std::views::drop_while([](const int n) { return n <= 5; });

  auto pipeline4 = numbers | std::views::reverse;

  execute_pipeline(pipeline1);
  execute_pipeline(pipeline2);
  execute_pipeline(pipeline3);
  execute_pipeline(pipeline4);

  return 0;
}
