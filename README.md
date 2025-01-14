# Assignement 

## Table of Contents
- [Overview](#overview)
- [Getting Started](#getting-started)
  - [Essentials](#essentials)
  - [Initisialing the project environment](#initisialing-the-project-environment)
- [File Structure](#file-structure)
- [Context Library](#context-library)
- [Tasks](#tasks)
  - [Task 1](#task-1)
  - [Task 2](#task-2)
  - [Task 3](#task-3)

## Overview
This project implements a cooperative fiber scheduler in C++, enabling lightweight user-space fibers to run within a single thread using cooperative multitasking. The runtime system supports fiber creation, context switching, and execution through a provided low-level context management library. The project is divided into three tasks: implementing basic context saving and switching, designing a round-robin scheduler to manage fiber execution, and enabling fibers to yield control for more flexible scheduling.

## Getting started
To get a copy of the project up and running on your local machine, follow these instructions.

## Essentials
C++ 17 compatible compiler (e.g g++ or clang++)

## Initisialing the project environment
1. Clone the repository and navigate into the project directory:
```bash
git clone https://gitlab.uwe.ac.uk/q2-alhendi/asp-final-assignement.git
```
2. To run Task 1 follow these steps:
```bash
cd ~/ASP-final/task1 
g++ fiber_scheduler.cpp context.s -o run
./run
```
3. To run Task 2 follow these steps:

For **main.cpp** tests
```bash
cd ~/ASP-final/task2
g++ main.cpp context.s -o run
./run
```
For **ExtraTesting.cpp** tests
```bash
cd ~/ASP-final/task2
g++ ExtraTesting.cpp context.s simpletest/simpletest.cpp -o test
./test
```
4. To run Task 3 follow these steps:

For **main.cpp** tests
```bash
cd ~/ASP-final/task3
g++ main.cpp context.s -o run
./run
```
For **ExtraTesting.cpp** tests
```bash
cd ~/ASP-final/task3
g++ ExtraTesting.cpp context.s simpletest/simpletest.cpp -o test
./run
```

## File Structure
**Hierarchical representation**
```bash
├── task1/
│   ├──fiber_scheduler.cpp 
│   ├── context.s     
│   └── context.hpp         
│
├── task2/
│   ├── simpletest/
│       ├── simpletest.cpp
│       └── simpletest.hpp
│   ├── scheduler.hpp 
│   ├── fiber.hpp
│   ├── main.cpp
│   ├── ExtraTesting.cpp
│   ├── context.s  
│   └── context.hpp          
│
├── task3/
│   ├── simpletest/
│       ├── simpletest.cpp
│       └── simpletest.hpp      
│   ├── scheduler.hpp     
│   ├── fiber.hpp
│   ├── main.cpp   
│   ├── ExtraTesting.cpp
│   ├── context.s
│   ├── context.hpp       
```
## Context Library
The context library, consisting of context.s (assembly file) and context.hpp (header file), provides essential low-level functions to manage execution contexts. It is implemented using the x86-64 Sys V ABI, enabling precise control over the CPU's registers and stack. These files are essential for implementing the fiber runtime across all 3 tasks.

**context.hpp**: Defines the `Context` structure, which stores the CPU state required for context switching:
- `rip` (instruction pointer)
- `rsp` (stack pointer)
- Preserved registers: `rbx`, `rbp`, `r12`, `r13`, `r14`, `r15`.
```c++
struct Context {
  void *rip, *rsp;
  void *rbx, *rbp, *r12, *r13, *r14, *r15;
};
```

Defines three external C functions:
- `get_context` (Context *c): Saves the current execution context into c.
- `set_context` (Context *c): Restores the execution context from c.
- `swap_context` (Context *out, Context *in): Switches between two contexts.
```c++
extern "C" int get_context(Context *c);
extern "C" void set_context(Context *c);
extern "C" void swap_context(Context *out, Context *in);
```
**context.s**: Implements the declared functions in assembly to interact directly with the CPU registers and stack.

## Task 1: Fiber Context Management
Task 1 focuses on implementing the foundation of a cooperative multitasking system by managing fiber execution contexts. It involves using a low-level context library to save and restore the execution state (instruction pointer, stack pointer, and registers) for fibers. The task includes creating independent stacks for fibers while adhering to the System V ABI requirements. Through this task, basic fiber execution is achieved by transferring control between fibers (foo and goo).

### Elements 
- Creating fibers
- Managing execution context
- Stack setup 
- Switching between fibers

### Implementation Details
The implementation of this task was done in the **fiber_scheduler.cpp**.

**Part 1**:

This part demonstrates how to save and restore the current execution state using `get_context` and `set_context`.
```c++
int main() {
    volatile int x = 0; 
    Context c1;

    if (get_context(&c1) == 0) {
        std::cout << "A message" << std::endl;
        if (x == 0) {
            x++;
            set_context(&c1);
        }
    }
```
The variable `x` (set to 0) is declared as volatile to prevent the compiler from optimizing it out. It is used as a marker to decide whether to jump back to the saved context or to continue execution.

An object `c1` is created of type `Context`. A `Context` stores the state of the program (like the instruction pointer and stack pointer) at the moment `get_context` is called. So `c1` is going to store the program's state.

```c++
if (get_context(&c1) == 0)
   std::cout << "A message" << std::endl;
```
The first time `get_context` is called it returns 0 so the condition is fulfilled and "a message" is printed.

```c++
if (x == 0) {
   x++;
   set_context(&c1);
}
```
This second if block also goes through as `x` is initialised to 0. `x` is incremented so it becomes 1. This ensures that the next time this block runs, the condition if (x == 0) is false, and the program doesn’t repeat this part of the code endlessly. After that, `set_context(&c1)` is called to restore the program's state from `c1`. This causes the program to jump back to the previously saved execution, which is where `get_context` was originally called. Therefore, "A message" is printed again, however the second if block/statement is not executed as x is now 1 and the condtion x==0 is not fulfilled.

**Part 2**:

To allow the fibers foo and goo to run independently, we need to allocate and configure separate stacks for each fiber.

```c++
char stack1[StackSize];
char stack2[StackSize];
```
Fibers foo and goo are allocated `StackSize` which is equal to 4096 bytes. This ensures that each fiber operates independently without interfering with the main program or other fibers.

```c++
char* sp1 = stack1 + StackSize;
char* sp2 = stack2 + StackSize;
```
The stack pointer (sp1 for foo and sp2 for goo) is initially set to the end of the allocated stack to make the stack grow downwards.

```c++
sp1 = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(sp1) & -16L); 
sp2 = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(sp2) & -16L); 
```
To comply with the System V ABI (Application Binary Interface), the stack pointer must be 16-byte aligned for proper execution.

```c++
sp1 -= 128; 
sp2 -= 128; 
```
The Red Zone is a 128-byte area below the stack pointer that is reserved for temporary data by the calling convention, it is left unused.

```c++
fooContext.rip = reinterpret_cast<void*>(foo);
fooContext.rsp = sp1; 

gooContext.rip = reinterpret_cast<void*>(goo);
gooContext.rsp = sp2; 
```
The `rip` (instruction pointer) points to the entry of the fiber function whether its foo or goo. When the fiber starts, execution begins at the specified function. While the `rsp` (stack pointer) points to the top of the initalised stack.

**Implementation of foo and goo**

These fibers are implemented at the top of the file and are called at the end of the main function to test their functionality.
```c++
void goo() {
    std::cout << "You called goo" << std::endl;
    set_context(&fooContext);
}
```
This is the `goo` fiber, which demonstrates cooperative multitasking by first printing the message "You called goo" to indicate its execution, and then transferring control to the `foo` fiber using the `set_context` function.

```c++
void foo() {
    std::cout << "You called foo" << std::endl;
    std::exit(0);
}
```
The `foo` fiber outputs the message "You called foo" to indicate its execution and then terminates the program using `std::exit(0)`. This demonstrates how a fiber can complete its task and terminate the entire application when required.

```c++
set_context(&gooContext);
```
This line initiates the execution of the fibers by using `set_context` to jump to the entry point of the `goo` fiber. This starts the execution flow, allowing the `goo` and `foo` fibers to run as described above.

### Output
![alt text](image.png)
This output confirms the successful execution of the program.
## Task 2: Scheduling the Fibers
The goal of task 2 is to implement fibers and a round-robin scheduler using the provided low level context-switching library (context.hpp and context.s).

### Elements 
* Creating a round-robin scheduler
* Managing a queue of fibers
* Implementing `spawn` to add fibers to the scheduler with a priority feature
* Implementing `do_it` to execute fibers sequentially
* Handling fiber completion with `fiber_exit`

### Changes from task 1
* Adding a Scheduler Class: A new scheduler.hpp file was created to implement the Scheduler class. The scheduler is responsible for managing fiber execution in a round-robin fashion.

* Adding a fiber class: A Fiber class was introduced in a separate fiber.hpp file to encapsulate the properties and behavior of a fiber, such as its stack pointer, instruction pointer, and execution context.

### Implementation details
**fiber.hpp** implementation:

**Snippet 1:**
```c++
class Fiber {
public:
    Fiber(void (*func)(), int* data = nullptr)
        : func_(func), data_(data), stack_(new char[StackSize]) { 
        sp_ = stack_ + StackSize;  
        sp_ = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(sp_) & -16L) - 128; 
        context_.rip = reinterpret_cast<void*>(func_);  
        context_.rsp = sp_;  
    }
```
This snippet demonstrates the declaration of the `Fiber` class, and implementation of its constructor. The `Fiber` class constructor initializes a fiber by setting up its execution environment. It takes a function pointer `func` and an optional shared data pointer `data` as arguments. It dynamically allocates a 4096-byte stack for the fiber to ensure independent execution, aligns the stack pointer `sp_` to 16 bytes to comply with the System V ABI, and reserves 128 bytes for the Red Zone. The `rip` (instruction pointer) is set to the entry point of the provided function, and the `rsp` (stack pointer) is set to the top of the aligned stack.

**Snippet 2:**
```c++
 ~Fiber() { 
    delete[] stack_; 
 }
```
This is the destructor, which ensures proper cleanup of the dynamically allocated stack to prevent memory leaks.

**Snippet 3:**
```c++
Context& get_context() { 
   return context_;
}
```
This `get_context` method returns the fiber's CPU execution context (rip and rsp), which is used to save and restore the fiber's state during execution.

**Snippet 4:**
```c++
int* get_data() {
   return data_;
}
``` 
This `get_data` method provides access to the optional shared  data pointer `data_`, allowing fibers to share and update values.

**Snippet 5:**
```c++
private:
    void (*func_)();
    Context context_;  
    char* sp_; 
    char* stack_;  
    int* data_;       
    int StackSize = 4096;  
};
```
Private members:
* func_: A function pointer to the fiber's entry function.
* context_: A Context object that stores the fiber's execution state (registers and stack pointer).
* sp_: A pointer to the top of the fiber's aligned stack.
* stack_: Dynamically allocated memory for the fiber's stack.
* data_: An optional pointer to shared data for communication between fibers.
```c++
class Fiber {
public:
    // Constructor: Initializes a fiber with a function pointer and optional shared data
    Fiber(void (*func)(), int* data = nullptr)
        : func_(func), data_(data), stack_(new char[StackSize]) {  // Allocate 4096 bytes for the stack
        sp_ = stack_ + StackSize;  // Point to the top of the stack
        sp_ = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(sp_) & -16L) - 128;  // Align stack to 16 bytes and adjust for Red Zone
        context_.rip = reinterpret_cast<void*>(func_);  // Set the instruction pointer to the fiber's function
        context_.rsp = sp_;  // Set the stack pointer to the top of the aligned stack
    }

    // Destructor: Frees the dynamically allocated stack
    ~Fiber() { 
        delete[] stack_; 
    }

    // Returns the execution context of the fiber
    Context& get_context() { 
        return context_; 
    }

    // Returns a pointer to the shared data, if any
    int* get_data() { 
        return data_; 
    }

private:
    void (*func_)();       // Pointer to the function executed by the fiber
    Context context_;      // Stores the fiber's CPU context (registers and stack pointer)
    char* sp_;             // Pointer to the top of the fiber's aligned stack
    char* stack_;          // Dynamically allocated memory for the fiber's stack
    int* data_;            // Optional pointer to shared data for communication between fibers
    int StackSize = 4096;
};
```
This is the complete implementation of the `fiber` class.

**Scheduler.hpp** implementation:

**Snippet 1:**
```c++
template <typename FiberType, typename QueueType = std::deque<FiberType*>>
class Scheduler {
public:
    Scheduler() : current_fiber_(nullptr) {
        get_context(&main_context_); 
    }
```
This snippet demonstrates the declaration of the Scheduler class template, which is a generalized implementation of a scheduler for managing and executing fibers. The `Scheduler` class is implemented as a template instead of a regular class to provide flexibility, reusability, and extensibility. Using a template allows the scheduler to be more adaptable to various needs without requiring significant changes to its core implementation. The class is designed to work with different types of fibers `FiberType` and queue implementations `QueueType` providing flexibility and reusability.

Template Parameters:
* FiberType: Represents the type of fibers managed by the scheduler.
* QueueType: Specifies the container type used to hold the fibers. By default, it uses std::deque, a double-ended queue that supports efficient insertion and removal from both ends.

The constructor initializes the Scheduler instance by saving the main execution context into the main_context_ member variable. The `current_fiber_` pointer is initialized to `nullptr`, indicating that no fiber is currently being executed at the time of the scheduler's creation.

**Snippet 2:**
```c++
~Scheduler() {
    for (Fiber* fiber : fibers_) {
        delete fiber;
    }
    }
```
This snippet demonstrates the destructor of the Scheduler class, responsible for cleaning up resources when an instance of the scheduler goes out of scope to prevent memory leaks.

It iterates through the container `fibers_` holding pointers to all fibers and calls delete on each pointer.

**Snippet 3:**
```c++
void spawn(FiberType* fiber, bool priority = false) {
        if(priority){
            fibers_.push_front(fiber);
        } else{
            fibers_.push_back(fiber);  // Add the fiber to the end of the queue
        }
}
```
This snippet demonstrates the implementation of the `spawn` function. The `spawn` method adds a fiber to the Scheduler's internal queue `fibers_` so that it can be scheduled and executed later. The method uses std::deque's push_back function to append the fiber to the back of the `fibers_` queue. This ensures that fibers are processed in a First-In-First-Out (FIFO) manner during scheduling. The bool priority is added to give priority to a certain fiber if assigned priority is assigned to true. However, the fibers are executed in FIFO manner by default if it is not assigned to true.

The `priority` parameter is a boolean flag that allows certain fibers to be prioritized. When priority is set to true, the method uses `std::deque`'s `push_front` function to add the fiber to the front of the queue. This ensures the prioritized fiber is executed before other fibers in the queue. By default, if `priority` is not set to `true`, fibers are executed in a standard FIFO order.

**Snippet 4:**
```c++
void do_it() {
        get_context(&main_context_);
        while (!fibers_.empty()) {  
            Fiber* fiber = fibers_.front(); 
            fibers_.pop_front();
            current_fiber_ = fiber; 
            set_context(&fiber->get_context());
        }
    }
```
This do_it method in the Scheduler class is responsible for running all the fibers in the scheduler's queue in a round-robin manner until all fibers are executed. It begins by saving the current state of the main thread into main_context_ using get_context, allowing the program to return here after each fiber's execution.

The loop iterates through the fibers_ queue until it is empty. In each iteration:

1. The front fiber is retrieved from the queue.
2. The fiber is removed from the queue using pop_front.
3. The current_fiber_ pointer is updated to track the fiber currently being executed, enabling operations like yielding or accessing fiber-specific data.
4. The set_context function switches execution to the fiber's saved context, transferring control to its associated function.

**Snippet 5:**
```c++
void fiber_exit() {
    set_context(&main_context_);  
}
```
This function transfers control from the current fiber back to the scheduler.

**Snippet 6:**
```c++
int* get_data() {
    return current_fiber_ ? current_fiber_->get_data() : nullptr;  
    }
```
This method retrieves a pointer to the shared data associated with the currently executing fiber.



```c++
// Template-based Scheduler class
template <typename FiberType, typename QueueType = std::deque<FiberType*>>
class Scheduler {
public:
    // Constructor to initialize the scheduler
    Scheduler() 
        : fibers_(), current_fiber_(nullptr) {
        get_context(&main_context_); // Save the main context
    }

    // Destructor to clean up fibers
    ~Scheduler() {
        for (FiberType* fiber : fibers_) {
            delete fiber;  // Delete each fiber in the queue
        }
    }

    // Add a new fiber to the scheduler's queue
    void spawn(FiberType* fiber, bool priority = false) {
        if(priority){
            fibers_.push_front(fiber);
        } else{
            fibers_.push_back(fiber);  // Add the fiber to the end of the queue
        }
    }

    // Execute all fibers in the queue sequentially
    void do_it() {
        get_context(&main_context_);  // Save the current context (main) to allow returning here later
        while (!fibers_.empty()) {    // Continue until all fibers are executed
            FiberType* fiber = fibers_.front();  // Get the next fiber in the queue
            fibers_.pop_front();      // Remove the fiber from the queue
            current_fiber_ = fiber;   // Set the current fiber being executed
            set_context(&fiber->get_context());  // Switch to the fiber's context and start execution
        }
    }

    // Called when a fiber finishes its task to return to the main context
    void fiber_exit() {
        set_context(&main_context_);  // Restore the main context, resuming execution in the scheduler
    }

    // Retrieve the shared data pointer of the currently running fiber
    int* get_data() {
        return current_fiber_ ? current_fiber_->get_data() : nullptr;  // Return data if a fiber is active
    }

private:
    QueueType fibers_;               // Queue container for fibers
    Context main_context_;           // Stores the execution context of the main function
    FiberType* current_fiber_ = nullptr; // Pointer to the fiber currently being executed
};
```
This is the complete implementation of the `Scheduler` class.

### Testing

**main.cpp** implementation:

The file showcases how the Scheduler class and Fiber class work together to manage and execute fibers in a cooperative multitasking environment.

**Snippet 1**
```c++
Scheduler<Fiber> s;
```
A global instance `s` of the `Scheduler` is created to manage and execute fibers.

```c++
inline void fiber_exit() { 
    s.fiber_exit();
}

inline int* get_data() { 
    return s.get_data();
}
```
These are the inline helper functions.`fiber_exit`
provides a convenient way for fibers to signal their completion and return control to the scheduler.

`get_data` Allows fibers to access the shared data associated with them via the `Scheduler` class.
This simplifies data sharing between fibers without requiring direct access to the scheduler.

**Snippet 2:**
```c++
void func1() {
    std::cout << "fiber 1 started" << std::endl;
    int* dp = get_data();
    if (dp) {
        std::cout << "fiber 1: shared data = " << *dp << std::endl;
        (*dp)++; 
        std::cout << "fiber 1: incremented shared data to " << *dp << std::endl;
    }
    fiber_exit();
}

void func2() {
    int* dp = get_data();
    std::cout << "fiber 2 started" << std::endl;
    if (dp) {
        std::cout << "fiber 2: shared data = " << *dp << std::endl;
    }
    fiber_exit();
}
```
This snippet illustrates how the two fiber functions, `func1` and `func2` fibers operate:

`func1`:

Accesses and modifies the shared data `dp` by incrementing its value. It demonstrates how fibers can communicate and modify shared resources.

`func2`:

Reads the shared data `dp` to confirm modifications made by func1.

Both functions use `fiber_exit` to signal their completion and return control to the scheduler.

**Snippet 3**
```c++
int main() {
    std::cout << "Main function started" << std::endl;

    int shared_value = 10;  
    std::cout << "Main: Initial shared value = " << shared_value << std::endl;

    Fiber* f2 = new Fiber(func2, &shared_value);
    Fiber* f1 = new Fiber(func1, &shared_value);
    

    s.spawn(f1);
    s.spawn(f2);

    s.do_it(); 

    std::cout << "Main function finished" << std::endl;
    return 0;
}
```
The variable `shared_value` is initialized in main and passed to the fibers. This demonstrates how fibers can share and manipulate common data.

`new Fiber(func1, &shared_value)` Creates a fiber to execute `func1`, with a pointer to `shared_value` as its associated data.

`s.spawn` Adds the newly created fiber to the scheduler's queue for execution.

`s.do_it` starts the scheduler, which sequentially executes all fibers in the queue until it is empty.

**ExtraTesting.cpp** implementation:

This file demonstrates the use of the SimpleTest framework to validate the functionality of the Scheduler and Fiber classes. I included this testing to ensure the classes work as expected in all scenarios. The SimpleTest framework was chosen for its ease of use, providing clear pass/fail results along with the time taken for each test execution.

```c++
DEFINE_TEST_G(SchedulerEmptyQueueTest, Fiber) {
    s.do_it();
    s.do_it(); 
    s.do_it(); 

   
    TEST_MESSAGE(s.get_data() == nullptr, "Scheduler did not handle empty queue sucessfully");
}
```
This test was made to verify that the scheduler can handle multiple empty queues without crashing.

`TEST_MESSAGE(s.get_data() == nullptr` is used to confirm that `s.get_data()` returns `nullptr`, indicating no active fiber.
```c++
DEFINE_TEST_G(SchedulerPriorityTest, Fiber) {
    int shared_value = 0;

    auto low_priority_fiber = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data += 1; 
        }
        s.fiber_exit();
    };

    auto high_priority_fiber = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data *= 5; 
        }
        s.fiber_exit();
    };


    s.spawn(new Fiber(low_priority_fiber, &shared_value));  
    s.spawn(new Fiber(high_priority_fiber, &shared_value),true); 

    s.do_it();

    TEST_MESSAGE(shared_value == 1, "Scheduler did not execute fibers in priority order!");
}
```
This test was made to verify the scheduler's ability to handle fibers with priority. Two fibers are spawned one with default priority (low) and another with high priority.

To confirm that the high_priority_fiber is being prioritized, even though it is spawned after the low-priority fiber, the test modifies the shared data in a specific order:

1. The high_priority_fiber multiplies the shared data by 5, which initially gives 0 because the shared data starts at 0.

2. The low_priority_fiber increments the shared data by 1.
If the scheduler correctly prioritizes the high_priority_fiber, the sequence will result in the shared data being 1 (0 * 5 + 1). However, if the low-priority fiber is executed first, the shared data would be 5 ((0 + 1) * 5), indicating incorrect prioritization.

This ensures the test provides a clear and verifiable result, demonstrating that the scheduler correctly handles priority scheduling.

`TEST_MESSAGE(shared_value == 1` validates that the shared data is 1, otherwise its gives an error.

```c++
DEFINE_TEST_G(SchedulerMultipleDataTest, Fiber) {
    int data1 = 1, data2 = 2;

    auto fiber_func1 = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data += 10;  
        }
        s.fiber_exit();
    };

    auto fiber_func2 = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            *shared_data += 10;  
        }
        s.fiber_exit();
    };

    s.spawn(new Fiber(fiber_func1, &data1));
    s.spawn(new Fiber(fiber_func2, &data2));

    s.do_it();

    TEST_MESSAGE(data1 == 11, "Fiber 1 failed to correctly modify its data!");
    TEST_MESSAGE(data2 == 12, "Fiber 2 failed to correctly modify its data!");
}
```
This test is to verify that different fibers can operate on their associated independent data. Two integer variables, `data1` and `data2`, are initialized with values 1 and 2. These variables represent the fiber-specific data that each fiber will modify.

This test has 2 assertions:

`TEST_MESSAGE(data1 == 11`
`TEST_MESSAGE(data2 == 12`

Each of these assertions validates that the data held by the fiber is incremented as expected.

```c++
DEFINE_TEST_G(FiberThreeFibersTest, Fiber) {
    int shared_value = 0;
    int switch_count = 0;

    auto fiber_func1 = []() {
        std::cout << "\nFiber 1 started" << std::endl;
        int* shared_data = s.get_data();
        if (shared_data) {
            std::cout << "Fiber 1: shared data = " << *shared_data << std::endl;
            (*shared_data) += 1; 
            std::cout << "Fiber 1: incremented shared data to " << *shared_data << std::endl;
        }
        
        s.fiber_exit();
    };

    auto fiber_func2 = []() {
        std::cout << "Fiber 2 started" << std::endl;
        int* shared_data = s.get_data();
        if (shared_data) {
            std::cout << "Fiber 2: shared data = " << *shared_data << std::endl;
            (*shared_data) += 2;
            std::cout << "Fiber 2: incremented shared data to " << *shared_data << std::endl;
        }
        s.fiber_exit();
    };

    auto fiber_func3 = []() {
        std::cout << "Fiber 3 started" << std::endl;
        int* shared_data = s.get_data();
        if (shared_data) {
            std::cout << "Fiber 3: shared data = " << *shared_data << std::endl;
            (*shared_data) += 3; 
            std::cout << "Fiber 3: incremented shared data to " << *shared_data << std::endl;
        }
        s.fiber_exit();
    };

    s.spawn(new Fiber(fiber_func1, &shared_value));
    s.spawn(new Fiber(fiber_func2, &shared_value));
    s.spawn(new Fiber(fiber_func3, &shared_value));

    s.do_it();

    TEST_MESSAGE(shared_value == 6, "Shared value is incorrect after three fibers execution!");
}
```
This tests ability of the Scheduler to execute multiple fibers sequentially, ensuring they correctly modify a shared piece of data. Three fibers increment the shared value (shared_value) by 1, 2, and 3, respectively, leading to a final value of 6.

`TEST_MESSAGE(shared_value == 6` this validates that the three fibers were executed correctly and the shared data between them was modified sucessfully.


### Output
main.cpp output
![alt text](image-1.png)
This output confirms the successful execution of the program. The fibers were executed in the order they were added to the scheduler's queue, demonstrating the correct implementation of the round-robin scheduling mechanism. Each fiber completed its task and returned control back to the scheduler as expected.

ExtraTesting.cpp (using simpletest) output
![alt text](image-2.png)
This output confirms the succesfull execution of all 4 tests mentioned above (5 assertions).
## Task 3: Implementing Yield For fibers
This task builds upon Task 2 by adding a yield functionality which allows the fibers to pause their execution and return control to the scheduler before completing.

### Changes from Task 2
* Introduction of `yield` functionality to the scheduler's class.

### Implementation Details

**scheduler.hpp** implementation: 

Only change made to this header file from task 2 was the addition of the `yield` function.

**Snippet 1**
```c++
void yield() {
    fibers_.push_back(current_fiber_);  // Requeue the current fiber
    swap_context(&current_fiber_->get_context(), &main_context_); // Swap back to main context
}
```
This `yield` method allows the fiber pause its exectuion and added back to the queue with the `fibers_.push_back(current_fiber_` call. After requeuing  it switches the control to the scheduler's `main_context_` with `swap_context`. This allows the scheduler's `do_it` method to determine the next fiber to execute, ensuring smooth resumption of paused fibers.

This enhancement supports cooperative multitasking by allowing fibers to pause and resume execution, making the scheduler more versatile and better suited for complex scenarios.

### Testing
**main.cpp** implementation:

The only difference in this file compared to Task 2's `main.cpp` is the addition of the `yield` method in the first fiber `func1` to test its functionality.

```c++
void func1() {
    std::cout << "fiber 1 before" << std::endl;
    s.yield();  
    std::cout << "fiber 1 after" << std::endl;
    fiber_exit();
}

void func2() {
    std::cout << "fiber 2 started" << std::endl;
    int* shared_data = get_data();
    if (shared_data) {
        std::cout << "fiber 2: shared data = " << *shared_data << std::endl;
    }
    fiber_exit();
}
```
This snippet shows how the `s.yield()` method in func1 pauses its execution, allowing the scheduler to switch control to the next fiber `func2` while also requeuing `func1`. After `func2` completes, the scheduler resumes execution of `func1` from where it paused. This ensures cooperative multitasking.

**ExtraTesting.cpp**

This file also uses the SimpleTest framework to validate the functionality of the Scheduler and Fiber classes, paritcularly the `yield` method to ensure that other aspects of it are tested, ensuring its functionality.

**Snippet 1**:
```c++
DEFINE_TEST_G(SchedulerConsecutiveYieldsTest, Fiber) {
    int shared_value = 0; 

    auto fiber_func = []() {
        int* shared_data = s.get_data(); 
        if (shared_data) {
            std::cout << "Fiber: Initial shared data = " << *shared_data << std::endl;
            (*shared_data) += 1; 
            s.yield();
            (*shared_data) += 2; 
            s.yield();
            (*shared_data) += 3; 
        }
        s.fiber_exit(); 
    };

    s.spawn(new Fiber(fiber_func, &shared_value));
    s.do_it(); 

    TEST_MESSAGE(shared_value == 6, "Consecutive yields did not work as expected!");
}
```
This test is designed to validate the functionality of the yield method when a single fiber performs multiple yields during its execution.

The `TEST_MESSAGE` validates that all yields are successfully executed, as the final value of the shared data, `shared_value`, must equal 6 (0 + 1 + 2 + 3). This ensures that the fiber correctly pauses and resumes its execution at each yield point, while maintaining the intended modifications to the shared data.

**Snippet 2**:
```c++
DEFINE_TEST_G(SchedulerPriorityWithYieldTest, Fiber) {
    int shared_value = 0; 

    auto low_priority_fiber = []() {
        int* shared_data = s.get_data(); 
        if (shared_data) {
            (*shared_data) += 1;
            s.yield();
            (*shared_data) += 1;
        }
        s.fiber_exit();
    };

    auto high_priority_fiber = []() {
        int* shared_data = s.get_data();
        if (shared_data) {
            (*shared_data) *= 5;
        }
        s.fiber_exit(); 
    };

    s.spawn(new Fiber(low_priority_fiber, &shared_value));  
    s.spawn(new Fiber(high_priority_fiber, &shared_value), true); 

    s.do_it(); 

    TEST_MESSAGE(shared_value == 2, "Priority with yield did not execute correctly!");
}
```
This test checks the interaction between priority scheduling and the yield functionality. It verifies whether the scheduler correctly handles high-priority fibers and ensures that the yield function allows fibers to pause and resume execution as expected.

`TEST_MESSAGE` here validates the success of the priority and yield. If the scheduler correctly prioritizes the `high_priority_fiber`, the sequence will result in the shared data being 2 (0 * 5 + 1+1). However, if the low-priority fiber is executed first, the shared data would be 10 ((0 + 1 + 1) * 5), indicating incorrect prioritization.

**Snippet 3**:
```c++
DEFINE_TEST_G(SchedulerYieldAfterExitTest, Fiber) {
    int shared_value = 0; 

    auto fiber_func = []() {
        int* shared_data = s.get_data(); 
        if (shared_data) {
            (*shared_data) += 10; 
        }
        s.fiber_exit(); 
        s.yield();
    };

    s.spawn(new Fiber(fiber_func, &shared_value));
    s.do_it();

    TEST_MESSAGE(shared_value == 10, "Yield after fiber exit did not work correctly!");
}
```
This test checks whether the yield function is triggered when called after `fiber_exit`. It verifies that yield does not execute or cause any crashes after the fiber has exited.

`TEST_MESSAGE` validates that no requeuing is occuring. If the `yield` was called and requeuing has occured, then `shared_value` would be 20 as it would be incremented twice (10+10).


### Output
main.cpp output
![alt text](image-3.png)
This output confirms that the `yield` method successfully handed control back to the scheduler, allowing it to switch to fiber 2 while requeuing fiber 1 for execution after.

ExtraTesting.cpp (using simpletest) output
![alt text](image-4.png)
This output confirms the succesfull execution of all 3 tests mentioned above.

















