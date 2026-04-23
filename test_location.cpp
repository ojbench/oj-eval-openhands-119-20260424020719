#include "src.hpp"
#include <iostream>

int main() {
    Location* p = new Register(42);
    std::cout << p->show() << "\n";
    std::cout << p->getId() << "\n";
    delete p;
    p = new StackSlot();
    std::cout << p->show() << "\n";
    std::cout << p->getId() << "\n";
    delete p;
    return 0;
}
