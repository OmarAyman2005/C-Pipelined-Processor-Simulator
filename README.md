# C Pipelined Processor Simulator

## 📌 Overview

This project is a C-based simulator for a simplified pipelined processor implementing a Von Neumann architecture. It demonstrates how instructions are fetched, decoded, and executed across multiple pipeline stages.

---

## ⚙️ Architecture

* 2048 × 32-bit memory
* 33 registers (R0–R31 + PC)
* Instruction parsing from assembly file
* Sequential and pipelined execution

---

## 🚀 Features

* Instruction parsing from `input.asm`
* Register file management
* Memory read/write operations
* Pipeline simulation (multi-stage execution)
* Cycle-by-cycle execution tracking
* Support for arithmetic, logical, and control instructions

---

## 🧠 Concepts Demonstrated

* Instruction set architecture (ISA)
* Pipelining and hazards
* Register and memory management
* Assembly parsing and execution
* Low-level CPU simulation

---

## 🛠️ Tech Stack

* Language: C
* Paradigm: Procedural programming

---

## ▶️ How to Run

1. Compile the project:

   ```bash
   gcc *.c -o simulator
   ```

2. Run:

   ```bash
   ./simulator
   ```

---

## 📁 Project Structure

* `main.c` → Entry point
* `parser.c` → Instruction parsing
* `pipeline.c` → Pipeline logic
* `memory.c` → Memory handling
* `registers.c` → Register operations
* `input.asm` → Input instructions

---

## 📌 Notes

* Designed for educational purposes in Computer Architecture
* Demonstrates core processor execution concepts
* Simulates pipeline behavior without hardware
