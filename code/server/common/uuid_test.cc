#include "utils.hpp"

int main()
{
    for (int i = 0; i < 10; i++) {
        std::cout << bite_im::uuid() << std::endl;
    }
    return 0;
}