#include <iostream>
#include <cstdint>
#include "context.hpp" // Include the provided context library

// Global declaration of contexts to allow cross-function switching
Context gooContext, fooContext;
int StackSize = 4096;
// Fiber function 'goo'
void goo() {
    std::cout << "You called goo" << std::endl;
    // Switch back to 'foo'
    set_context(&fooContext);
}

// Fiber function 'foo'
void foo() {
    std::cout << "You called foo" << std::endl;
    std::exit(0); // Exit after executing
}

// Main function
int main() {
    // Part 1: Context switching within the same block
    volatile int x = 0; // Prevent compiler optimizations
    Context c1;

    if (get_context(&c1) == 0) {
        std::cout << "A message" << std::endl;
        if (x == 0) {
            x++; // Increment 'x' to avoid infinite loop
            set_context(&c1); // Restore the saved context
        }
    }

    // Part 2: Fiber setup for 'foo'
    char stack1[StackSize]; // Allocate stack for 'foo'
    char* sp1 = stack1 + StackSize; // Stack grows downward
    sp1 = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(sp1) & -16L); // Align to 16 bytes
    sp1 -= 128; // Account for Red Zone

    fooContext.rip = reinterpret_cast<void*>(foo); // Set the entry point to 'foo'
    fooContext.rsp = sp1; // Set the stack pointer

    // Fiber setup for 'goo'
    char stack2[StackSize]; // Allocate stack for 'goo'
    char* sp2 = stack2 + StackSize; // Stack grows downward
    sp2 = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(sp2) & -16L); // Align to 16 bytes
    sp2 -= 128; // Account for Red Zone

    gooContext.rip = reinterpret_cast<void*>(goo); // Set the entry point to 'goo'
    gooContext.rsp = sp2; // Set the stack pointer

    set_context(&gooContext);

    return 0; // This is reached only if all fibers complete
}
