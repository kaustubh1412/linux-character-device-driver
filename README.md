# Linux Character Device Driver & Hardware Simulator

A custom Loadable Kernel Module (LKM) developed in C to simulate high-speed user-to-hardware data transfers. This project demonstrates strict kernel-space concurrency management, safe memory boundary handling, and custom hardware state configuration via `ioctl`.

## Key Systems Architecture Concepts
* **Concurrency Control:** Utilizes kernel `mutex` locks to safely synchronize blocking `read` and `write` file operations across multiple user-space threads.
* **Atomic State Management:** Implements `spinlock_t` to manage fast, non-sleeping, atomic updates to hardware polling statistics, preventing race conditions during IOCTL calls.
* **Boundary Safety:** Enforces safe memory transactions between user-space and kernel-space utilizing `copy_to_user()` and `copy_from_user()` to prevent buffer overflows and segmentation faults.
* **IOCTL Interface:** Custom magic numbers and command macros (`_IOR`, `_IOW`) implemented to handle out-of-band hardware configuration and state polling.

## Build & Deployment
1. **Compile the Kernel Module and Test App:**
   ```bash
   make all
