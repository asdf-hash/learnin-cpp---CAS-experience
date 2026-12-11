#include <cctype>
#include <iterator>
#include <regex>
#include <string_view>
import std;

import calcs;

enum Operations { non, add, sub, mul, divi };

int main() {
  std::string input{};
  std::cout << "WELCOME TO MY CALCULATOR APP, TYPE IN THIS FORMAT: (2 + 3) * 4\n";
  std::getline(std::cin, input);

  double result{};

  char op{};

  for (const auto word : std::views::split(input, ' ')) {
    if (std::isdigit(*word.begin())) {
      std::string_view str(word);
      int temp{};
      std::from_chars(str.data(), str.data() + str.size(), temp);
      switch (int(op)) {
        case non:
          result = temp;
          break;
        case add:
          result += temp;
          break;
        case sub:
          result -= temp;
          break;
        case mul:
          result *= temp;
          break;
        case divi:
          result /= temp;
          break;
      }
      op = 0;
    } else {
      switch (int(*word.begin())) {
        case int('+'):
          op = add;
          break;
        case int('-'):
          op = sub;
          break;
        case int('*'):
          op = mul;
          break;
        case int('/'):
          op = divi;
          break;
      }
    }
  }

  std::cout << result;
}
