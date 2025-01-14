#include <iostream>
#include <memory> // For std::unique_ptr
#include "fiber.hpp"
#include "scheduler.hpp"

// Define the global scheduler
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
    std::cout << "fiber 1 started" << std::endl;
    int* dp = get_data();
    if (dp) {
        std::cout << "fiber 1: shared data = " << *dp << std::endl;
        (*dp)++;  // Increment the shared data
        std::cout << "fiber 1: incremented shared data to " << *dp << std::endl;
    }
    fiber_exit();
}

// Fiber function 2
void func2() {
    int* dp = get_data();
    std::cout << "fiber 2 started" << std::endl;
    if (dp) {
        std::cout << "fiber 2: shared data = " << *dp << std::endl;
    }
    fiber_exit();
}


int main() {
    std::cout << "Main function started" << std::endl;

    int shared_value = 10;  // Shared data between fibers
    std::cout << "Main: Initial shared value = " << shared_value << std::endl;

    Fiber* f2 = new Fiber(func2, &shared_value);
    Fiber* f1 = new Fiber(func1, &shared_value);
    

    s.spawn(f1);
    s.spawn(f2);

    s.do_it(); // Execute fibers

    std::cout << "Main function finished" << std::endl;
    return 0;
}

