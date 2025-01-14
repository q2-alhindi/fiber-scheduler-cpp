#include <iostream>
#include "fiber.hpp"
#include "scheduler.hpp"

// Global instance of the Scheduler
Scheduler<Fiber> s;

// Inline helper function for fibers to signal their completion
inline void fiber_exit() { 
    s.fiber_exit();
}

// Inline helper function to access shared data from the currently running fiber
inline int* get_data() { 
    return s.get_data();
}


// Fiber function 1
void func1() {
    std::cout << "fiber 1 before" << std::endl;
    s.yield();  // Yield control back to the scheduler
    std::cout << "fiber 1 after" << std::endl;
    fiber_exit();
}

// Fiber function 2
void func2() {
    std::cout << "fiber 2 started" << std::endl;
    int* shared_data = get_data();
    if (shared_data) {
        std::cout << "fiber 2: shared data = " << *shared_data << std::endl;
    }
    fiber_exit();
}

int main() {
    std::cout << "Main function started" << std::endl;

    int shared_value = 10;  // Shared data between fibers

    Fiber* f2 = new Fiber(func2, &shared_value);
    Fiber* f1 = new Fiber(func1, &shared_value);
    

    s.spawn(f1);
    s.spawn(f2);

    s.do_it();

    std::cout << "Main function finished" << std::endl;
    return 0;
}
