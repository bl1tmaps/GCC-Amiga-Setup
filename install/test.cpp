#include <iostream>

int main() {
    auto x = {1, 2, 3, 4, 5};
    for (auto &y : x) {
        std::cout << "Hi " << y << std::endl;
    }
}
