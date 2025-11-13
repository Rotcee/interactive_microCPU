# Simple CPU Simulator

This project is a simple CPU simulator created for an ASOC (student association) workshop. It simulates a basic Von Neumann architecture CPU, including registers, memory, and a simple instruction set. The main goal of this project is to provide a hands-on example to understand the fundamental concepts of computer architecture.

## Getting Started

These instructions will get you a copy of the project up and running on your local machine for educational purposes.

### Prerequisites

To compile and run this project, you will need a C compiler, like GCC.

**Windows:**
You can install MinGW-w64 to get GCC.

**Linux:**
You can install GCC using your distribution's package manager. For example, on Debian/Ubuntu:
```bash
sudo apt-get update
sudo apt-get install build-essential
```

**macOS:**
You can install the Command Line Tools for Xcode to get GCC.

### Downloading

You can download the project files directly from the GitHub repository or clone the repository using git:

```bash
git clone https://github.com/your-username/interactive_microprocessor.git
cd interactive_microprocessor
```

### Compiling

Once you have the source code, you can compile the program using GCC:

```bash
gcc cpu_presentation.c -o cpu_simulator
```

This will create an executable file named `cpu_simulator` (or `cpu_simulator.exe` on Windows).

### Running the Simulator

To run the simulator, execute the compiled program from your terminal:

```bash
./cpu_simulator
```

The simulator will start, and you can step through the program's execution by pressing `Enter` at each step. The simulator will display the state of the CPU registers and memory after each instruction.

## Usage

The simulator is interactive. After running the executable, you will see the initial state of the CPU. Each time you press `Enter`, the CPU will execute one instruction and display the updated state. This allows you to see how the program is being executed step-by-step.

The program loaded into the simulator's memory calculates the sum of numbers from 5 down to 1. The final result will be stored in memory address 34.
