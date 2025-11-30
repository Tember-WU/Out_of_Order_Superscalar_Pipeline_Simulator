# Out-of-Order Superscalar Processor Simulator (Project 3)

## Overview
This project implements a cycle-accurate simulator of an **out-of-order superscalar processor**, following the specification provided in the Project 3 document.  
The simulator models all major pipeline stages, register renaming, out-of-order issue, in-order commit, and pipeline resource constraints.

Development:
- A complete simulator (`sim_proc.cc` + `sim_proc.h`)
- Full support for ROB, IQ, Rename Map Table, register bundles
- Accurate modeling of FE → DE → RN → RR → DI → IS → EX → WB → RT pipeline
- Performance experiments and result analysis
- IPC graphs for gcc and perl benchmarks


---

## Processor Pipeline Modeled

The processor supports **superscalar width = W**, meaning each stage processes a bundle of up to W instructions per cycle.

### Pipeline Stages
1. **Fetch (FE)**  
   - Reads up to W instructions per cycle from trace  
   - Stops when trace is depleted or DE is full

2. **Decode (DE)**  
   - Moves decode bundle to RN if RN is empty

3. **Rename (RN)**  
   Implements register renaming:  
   - Allocates ROB entries  
   - Renames sources using RMT  
   - Renames destination to new ROB tag  
   - Updates RMT with new mapping

4. **Register Read (RR)**  
   - Checks readiness of source operands (ARF or ROB)  
   - Moves bundle to DI if DI is empty

5. **Dispatch (DI)**  
   - Inserts ready DI bundle to IQ  
   - Must have enough free IQ slots

6. **Issue (IS)**  
   - Oldest-first issuing  
   - Issue up to `WIDTH` instructions per cycle  
   - Adds instruction to Execute List with appropriate latency

7. **Execute (EX)**  
   - Counts down latency  
   - On the last cycle:
     - Moves instruction to WB  
     - Wakes up dependent operands in IQ, RR, DI  

8. **Writeback (WB)**  
   - Marks corresponding ROB entry as ready  
   - Moves result to ROB for in-order commit

9. **Retire (RT)**  
   - Retires up to `WIDTH` instructions per cycle  
   - Commits in program order  
   - Clears RMT mappings  
   - Prints timing report for each retired instruction

---

## Key Data Structures

### 1. `Operand`
Stores either an ARF index or a ROB tag:
```
value             // reg idx or ROB tag
is_tag            // true if ROB tag
ready             // ready bit
origin_reg_value  // needed for printing
```

### 2. `instruction_params`
Contains:
```
PC, seq_no, op_type
src1, src2, dest (Operand)
valid flag
FE/DE/RN/RR/DI/IS/EX/WB/RT timestamps
```

### 3. `Reorder Buffer (ROB)`
Circular buffer:
```
tag, dst, rdy, pc
instruction_params INSTRUCTION
```

### 4. `RMT (Rename Map Table)`
```
reg_idx
valid
ROB_tag
```

### 5. `Issue Queue`
Holds renamed instructions waiting for operands:
```
IQ_entry_params {valid, instruction}
```

### 6. `Execute List`
Models issued instructions currently executing.

---

## Build Instructions

### Compile using the provided `Makefile`:
```
make clean
make
```

### Run:
Format:
```
./sim <ROB_SIZE> <IQ_SIZE> <WIDTH> <TRACE_FILE>
```

Example:
```
./sim 128 32 4 val_trace_gcc1
```

---

## Output Format

The simulator prints:
- Command
- Processor configuration
- Number of retired instructions
- Total cycles
- IPC

Each retired instruction prints timing breakdown:
```
<seq> fu{x} src{a,b} dst{c} FE{s,d} DE{s,d} ... RT{s,d}
```

---



## Project Structure

```
OOO_Superscalar_Pipeline_Simulator/
├── src                # Main simulator implementation
├── proj3-v1.0.pdf     # Official project specification
├── proj3-traces/      # Provided trace files
├── validation/        # Validation outputs for self-grading
├── tool/              # Optional visualization aid
├── README.md          # Project documentation
└── report.pdf         # Project experiment report
```

---

## Course Info

**Course:** ECE 563 – Microprocessor Architecture (Graduate Section)  
**Instructor:** Prof. Eric Rotenberg  
**Institution:** North Carolina State University  
**Semester:** Fall 2025  

---

## Author
 **Tember Wu**  
 *North Carolina State University, Department of Electrical & Computer Engineering*  
 *tember.shuweiwu@gmail.com* 