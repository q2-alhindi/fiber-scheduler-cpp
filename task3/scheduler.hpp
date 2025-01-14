#include <deque>
#include "fiber.hpp"
#include "context.hpp"

// Template-based Scheduler class
template <typename FiberType, typename QueueType = std::deque<FiberType*>>
class Scheduler {
public:
    // Constructor to initialize the scheduler
    Scheduler() : current_fiber_(nullptr) {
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

    // Yield execution back to the scheduler and requeue the current fiber
    void yield() {
        fibers_.push_back(current_fiber_);  // Requeue the current fiber
        swap_context(&current_fiber_->get_context(), &main_context_); // Swap back to main context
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
