#include "simpletest/simpletest.h"      // Include the SimpleTest framework
#include "scheduler.hpp"
#include <iostream>

// Define test groups
char const *groups[] = {
    "Fiber", // Group name for organizing tests
};

// Global instance of the Scheduler
Scheduler<Fiber> s;

DEFINE_TEST_G(SchedulerConsecutiveYieldsTest, Fiber) {
    int shared_value = 0; // Shared data between fibers

    // Define a single fiber function
    auto fiber_func = []() {
        int* shared_data = s.get_data(); // Get shared data
        if (shared_data) {
            std::cout << "Fiber: Initial shared data = " << *shared_data << std::endl;
            (*shared_data) += 1; // Increment by 1
            s.yield(); // First yield
            (*shared_data) += 2; // Increment by 2 after resumption
            s.yield(); // Second yield
            (*shared_data) += 3; // Increment by 3 after resumption
        }
        s.fiber_exit(); // Exit the fiber
    };

    // Spawn the fiber with shared data
    s.spawn(new Fiber(fiber_func, &shared_value));
    s.do_it(); // Execute the scheduler

    // Validate the final shared_value
    TEST_MESSAGE(shared_value == 6, "Consecutive yields did not work as expected!");
}

DEFINE_TEST_G(SchedulerPriorityWithYieldTest, Fiber) {
    int shared_value = 0; // Shared data between fibers

    // Define a low-priority fiber function
    auto low_priority_fiber = []() {
        int* shared_data = s.get_data(); // Get shared data
        if (shared_data) {
            (*shared_data) += 1; // Increment by 1
            s.yield(); // Yield control back to the scheduler
            (*shared_data) += 1; // Increment by 1 again after resumption
        }
        s.fiber_exit(); // Exit the fiber
    };

    // Define a high-priority fiber function
    auto high_priority_fiber = []() {
        int* shared_data = s.get_data(); // Get shared data
        if (shared_data) {
            (*shared_data) *= 5; // Multiply by 5
        }
        s.fiber_exit(); // Exit the fiber
    };

    // Spawn fibers: high-priority first, then low-priority
    s.spawn(new Fiber(low_priority_fiber, &shared_value));  // Low priority
    s.spawn(new Fiber(high_priority_fiber, &shared_value), true); // High priority

    s.do_it(); // Execute the scheduler

    // Validate the final shared_value
    TEST_MESSAGE(shared_value == 2, "Priority with yield did not execute correctly!");
}

DEFINE_TEST_G(SchedulerYieldAfterExitTest, Fiber) {
    int shared_value = 0; // Shared data for the fiber

    // Define a fiber function
    auto fiber_func = []() {
        int* shared_data = s.get_data(); // Get shared data
        if (shared_data) {
            (*shared_data) += 10; // Increment by 10
        }
        s.fiber_exit(); // Exit the fiber
        s.yield(); // Attempt to yield after exit (should have no effect)
    };

    // Spawn the fiber with shared data
    s.spawn(new Fiber(fiber_func, &shared_value));
    s.do_it(); // Execute the scheduler

    // Validate the final shared_value
    TEST_MESSAGE(shared_value == 10, "Yield after fiber exit did not work correctly!");
}


// Main function to run tests
int main() {
    bool pass = true;
    for (auto group : groups) {
        pass &= TestFixture::ExecuteTestGroup(group, TestFixture::Verbose); //Run all tests in the Fiber group
    }
    return pass ? 0 : 1; // Return success if all tests pass
}
