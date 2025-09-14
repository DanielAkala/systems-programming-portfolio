# Dining Philosophers Deadlock Solutions

## 📌 Project Overview
This project explores different concurrency strategies to solve the **Dining Philosophers problem**.  
It includes:
- A "weirdo" custom solution
- A semaphore-based countdown solution
- Mutex-based deadlock prevention

## 🛠 Languages & Tools
- C
- Rust
- Pthreads
- Semaphores & Mutexes
- Linux (Ubuntu/WSL)

## ⚙️ How to Compile & Run
```bash
# Example (C version)
gcc weirdo_main.c -lpthread -o weirdo
./weirdo

gcc countdown_main.c -lpthread -o countdown
./countdown

🖥 Sample Output
Philosopher 1 is thinking...
Philosopher 1 picked up left chopstick
Philosopher 1 picked up right chopstick
Philosopher 1 is eating...
Philosopher 1 put down chopsticks

📚 What I Learned
How thread synchronization works in practice
Comparing semaphore vs mutex solutions for concurrency
Tradeoffs between fairness and performance in resource allocation
