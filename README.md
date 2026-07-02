# MIPS Assembler

A **C-based MIPS Assembler** developed for **COMP 451 Assignment 2**. This project converts a supported subset of MIPS assembly instructions into hexadecimal machine code using a two-pass assembly process.

---

## GitHub Description

A C-based MIPS assembler that converts supported MIPS assembly instructions into machine code using two-pass label processing.

---

## Project Overview

This project implements a simple assembler for selected MIPS instructions. The assembler reads an input file containing MIPS assembly code, processes labels, assigns instruction addresses, and generates the corresponding machine code.

The program follows a **two-pass assembler design**:

1. **Pass 1:** Reads the assembly file, assigns memory addresses to instructions, and stores labels in a label table.
2. **Pass 2:** Encodes each instruction into hexadecimal machine code using MIPS instruction formats.

This project demonstrates important concepts from compiler construction and computer architecture, including instruction encoding, register mapping, label handling, branch offset calculation, jump address calculation, and file-based assembly processing.

---

## Features

- Reads MIPS assembly instructions from an input file
- Converts assembly code into hexadecimal machine code
- Uses a two-pass assembly process
- Detects labels and stores their addresses
- Supports branch and jump label resolution
- Assigns instruction addresses starting from `0x00400000`
- Supports both numeric and named MIPS registers
- Handles R-type, I-type, memory, branch, and jump instructions
- Displays the original assembly program before machine code output
- Prints instruction address, encoded machine code, and original instruction

---

## Supported Instructions

```text
add
and
or
xor
slt
addi
andi
ori
lw
sw
beq
j
```

---

## Technologies Used

- **Programming Language:** C
- **Compiler:** GCC
- **Concepts:** MIPS Assembly, Two-Pass Assembler, Instruction Encoding, File Handling, String Processing, Label Table, Register Mapping

---

## Project Structure

```text
COMP451_B_271047420_Assgn2/
│
├── code.c
├── assembler
├── in1
├── in2
├── in3
├── in4
├── in5
├── in6
├── s1.png
├── s2.png
├── s3.png
├── s4.png
├── s5.png
└── s6.png
```

---

## Recommended GitHub Files

The file named `assembler` is a compiled executable. It can be generated again from `code.c`, so uploading it to GitHub is optional.

Recommended files to upload:

```text
code.c
in1
in2
in3
in4
in5
in6
s1.png
s2.png
s3.png
s4.png
s5.png
s6.png
README.md
```

Optional `.gitignore` entry:

```gitignore
assembler
assembler.exe
```

---

## Compilation

```bash
gcc code.c -o assembler
```

For Windows:

```bash
gcc code.c -o assembler.exe
```

---

## How to Run

```bash
./assembler in1
```

For Windows:

```bash
assembler.exe in1
```

You can test all sample input files:

```bash
./assembler in1
./assembler in2
./assembler in3
./assembler in4
./assembler in5
./assembler in6
```

---

## Example Input

```asm
addi $10,$12,10
addi $11,$12,20
add $13,$10,$11
sw $13,0($12)
lw $14,0($12)
```

---

## Example Output

```text
Assembly language program:
addi $10,$12,10
addi $11,$12,20
add $13,$10,$11
sw $13,0($12)
lw $14,0($12)

Machine Code:
0x00400000 0x218A000A addi $10,$12,10
0x00400004 0x218B0014 addi $11,$12,20
0x00400008 0x014B6820 add $13,$10,$11
0x0040000C 0xAD8D0000 sw $13,0($12)
0x00400010 0x8D8E0000 lw $14,0($12)
```

---

## How the Assembler Works

### Pass 1: Label and Address Processing

The assembler reads the input file line by line and assigns instruction addresses starting from:

```text
0x00400000
```

Each real instruction increases the address by 4 bytes. Labels are stored in a label table so that they can be used later in branch and jump instructions.

Example:

```asm
loop:
addi $s0,$s0,1
j loop
```

---

### Pass 2: Instruction Encoding

After labels are processed, the assembler converts each instruction into machine code. It supports:

```text
R-type instructions
I-type instructions
Memory access instructions
Branch instructions
Jump instructions
```

The final output displays:

```text
Instruction Address | Machine Code | Original Instruction
```

---

## Register Support

The assembler supports both numeric and named MIPS registers.

Examples:

```asm
add $13,$10,$11
addi $12,$9,4
add $t1,$t2,$t3
addi $s0,$zero,0
sw $t3,0($sp)
```

Supported named registers include:

```text
$zero, $at, $v0, $v1
$a0 - $a3
$t0 - $t9
$s0 - $s7
$k0, $k1
$gp, $sp, $fp, $ra
```

---

## Input Files

The project includes six sample input files:

```text
in1
in2
in3
in4
in5
in6
```

These files test arithmetic operations, logical operations, memory access, branches, jumps, loops, and labels.

---

## Screenshots

The project includes screenshots showing sample outputs:

```text
s1.png
s2.png
s3.png
s4.png
s5.png
s6.png
```

To display them in GitHub README:

```markdown
![Output Screenshot 1](s1.png)
![Output Screenshot 2](s2.png)
![Output Screenshot 3](s3.png)
![Output Screenshot 4](s4.png)
![Output Screenshot 5](s5.png)
![Output Screenshot 6](s6.png)
```

---

## Concepts Practiced

- MIPS instruction formats
- Machine code generation
- Assembly language processing
- Two-pass assembler design
- Label table implementation
- Branch offset calculation
- Jump address calculation
- Register number mapping
- File handling in C
- String parsing in C
- Hexadecimal output formatting
- Computer architecture fundamentals

---

## Limitations

- Supports only a limited subset of MIPS instructions.
- Does not support all MIPS pseudo-instructions.
- Does not include advanced error reporting.
- Input syntax must follow the expected format.
- The assembler outputs hexadecimal machine code only.
- Comments inside input files may not be fully supported.

---

## Course Information

- **Course:** COMP 451
- **Assignment:** Assignment 2
- **Project:** MIPS Assembler
- **Language:** C

---

## License

This project is intended for academic and learning purposes.
