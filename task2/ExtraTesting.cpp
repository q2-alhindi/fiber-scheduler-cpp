#include "simpletest/simpletest.h"      // Include the SimpleTest framework
#include "scheduler.hpp"
#include <iostream>

// Define test groups
char const *groups[] = {
    "Fiber", // Group name for organizing tests
};

// Global instance of the Scheduler
Scheduler<Fiber> s;

// Test to verify the scheduler handles an empty queue gracefully
DEFINE_TEST_G(SchedulerEmptyQueueTest, Fiber) {
    s.do_it(); // Execute the scheduler with an empty queue (first run)
    s.do_it(); // Execute again (second run)
    s.do_it(); // Execute once more (third run)

    // Check if the scheduler handled the empty queue without issues
    TEST_MESSAGE(s.get_data() == nullptr, "Scheduler did not handle empty queue successfully");
}

// Test to validate execution of three fibers sequentially with shared data modification
DEFINE_TEST_G(FiberThreeFibersTest, Fiber) {
    int shared_value = 0; // Shared data between fibers

    // Define three fiber functions
    auto fiber_func1 = []() {
        std::cout << "\nFiber 1 started" << std::endl;
        int* shared_data = s.get_data();
        if (shared_data) {
            std::cout << "Fiber 1: shared data = " << *shared_data << std::endl;
            (*shared_data) += 1;  // Increment shared data by 1
            std::cout << "Fiber 1: incremented shared data to " << *shared_data << std::endl;
        }
        s.fiber_exit(); // Exit the fiber
    };

    auto fiber_func2 = []() {
        std::cout << "Fiber 2 started" << std::endl;
        int* shared_data = s.get_data();
        if (shared_data) {
            std::cout << "Fiber 2: shared data = " << *shared_data << std::endl;
            (*shared_data) += 2;  // Increment shared data by 2
            std::cout << "Fiber 2: incremented shared data to " << *shared_data << std::endl;
        }
        s.fiber_exit(); // Exit the fiber
    };

    auto fiber_func3 = []() {
        std::cout << "Fiber 3 started" << std::endl;
        int* shared_data = s.get_data();
        if (shared_data) {
            std::cout << "Fiber 3: shared data = " << *shared_data << std::endl;
            (*shared_data) += 3;  // Increment shared data by 3
            std::cout << "Fiber 3: incremented shared data to " << *shared_data << std::endl;
        }
        s.fiber_exit(); // Exit the fiber
    };

    // Spawn the fibers
    s.spawn(new Fiber(fiber_func1, &shared_value)); // Add fiber_func1 to the scheduler
    s.spawn(new Fiber(fiber_func2, &shared_value)); // Add fiber_func2 to the scheduler
    s.spawn(new Fiber(fiber_func3, &shared_value)); // Add fiber_func3 to the scheduler

    // Execute the scheduler
    s.do_it();

    // Validate the shared value after execution
    TEST_MESSAGE(shared_value == 6, "Shared value is incorrect after three fibers execution!");
}

// Test to validate multiple fibers modifying independent data
DEFINE_TEST_G(SchedulerMultipleDataTest, Fiber) {
    int data1 = 1, data2 = 2; // Independent data for each fiber

    // Define fiber functions
    auto fiber_func1 = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data += 10;  // Modify data by adding 10
        }
        s.fiber_exit(); // Exit the fiber
    };

    auto fiber_func2 = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data += 10;  // Modify data by adding 10
        }
        s.fiber_exit(); // Exit the fiber
    };

    // Create and spawn fibers
    s.spawn(new Fiber(fiber_func1, &data1)); // Associate fiber_func1 with data1
    s.spawn(new Fiber(fiber_func2, &data2)); // Associate fiber_func2 with data2

    // Execute the scheduler
    s.do_it();

    // Validate results
    TEST_MESSAGE(data1 == 11, "Fiber 1 failed to correctly modify its data!");
    TEST_MESSAGE(data2 == 12, "Fiber 2 failed to correctly modify its data!");
}

// Test to verify priority scheduling
DEFINE_TEST_G(SchedulerPriorityTest, Fiber) {
    int shared_value = 0; // Shared data

    // Define fiber functions
    auto low_priority_fiber = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data += 1; // Modify shared data
        }
        s.fiber_exit(); // Exit the fiber
    };

    auto high_priority_fiber = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data *= 5; // Modify shared data
        }
        s.fiber_exit(); // Exit the fiber
    };

    // Spawn fibers with priority
    s.spawn(new Fiber(low_priority_fiber, &shared_value));  // Lower priority
    s.spawn(new Fiber(high_priority_fiber, &shared_value), true); // Higher priority

    // Execute the scheduler
    s.do_it();

    // Validate the shared value after execution
    TEST_MESSAGE(shared_value == 1, "Scheduler did not execute fibers in priority order!");
}

// Main function to run tests
int main() {
    bool pass = true;
    for (auto group : groups) {
        pass &= TestFixture::ExecuteTestGroup(group, TestFixture::Verbose); // Run all tests in the Fiber group
    }
    return pass ? 0 : 1; // Return success if all tests pass
}
