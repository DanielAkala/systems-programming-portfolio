# Banker's Algorithm Resource Allocation Simulator

## 📌 Project Overview
This project implements the **Banker's Algorithm** for safe resource allocation.  
It ensures that the system remains in a **safe state** by checking available resources before granting requests, preventing deadlocks.

## 🛠 Languages & Tools
- C
- Pthreads
- Linux (Ubuntu/WSL)

## ⚙️ How to Compile & Run
```bash
gcc bankers.c -lpthread -o bankers
./bankers

🖥 Sample Output
Process 1 is requesting resources...
System is in a SAFE state.
Resources allocated successfully.

📚 What I Learned
How operating systems handle resource allocation

Deadlock avoidance strategies

Thread synchronization using mutexes and condition variables
