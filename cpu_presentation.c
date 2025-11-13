/****************************************************************************
*                                                                            *
*                      SIMPLE CPU SIMULATOR                                  *
*                                                                            *
*   This code simulates the operation of a very basic CPU to                 *
*   understand the fundamental concepts of computer architecture.            *
*                                                                            *
*   Authors: [BlackL]                                                        *
*                                                                            *
****************************************************************************/

#include <stdio.h>
#include <stdint.h>

/*
==============================================================================
//                                                                          //
//        1: SYSTEM ARCHITECTURE                                            //
//                                                                          //
==============================================================================

*   Our system has a main memory and a CPU.
*   The memory is where both instructions and data are stored.
*   This is known as VON NEUMANN ARCHITECTURE.

*/

// --- Memory Definition ---
// We use an array of 4096 16-bit words.
// It's like having 4KB of RAM.
#define MEM_SIZE 4096
uint16_t mem[MEM_SIZE];


/*
==============================================================================
//                                                                          //
//        2: THE CPU REGISTERS                                              //
//                                                                          //
==============================================================================

*   Inside the CPU, we have small high-speed memory spaces
*   called REGISTERS. Each one has a special purpose.

*/

// --- Main Registers ---
uint16_t x   = 0;  // X REGISTER: General purpose, often used as an index.
uint16_t acc = 0;  // ACCUMULATOR (ACC): Stores the results of operations.
uint16_t pc  = 0;  // PROGRAM COUNTER (PC): Points to the next instruction to be executed.


/*
==============================================================================
//                                                                          //
//        3: THE STATUS REGISTER (FLAGS)                                    //
//                                                                          //
==============================================================================

*   The CPU needs to know what happened in the last operation. For that,
*   it uses FLAGS, which are bits that are set or cleared.

*/

struct status_reg {
    uint8_t z : 1;  // ZERO FLAG (Z): Set (1) if the result of an operation is 0.
    uint8_t n : 1;  // NEGATIVE FLAG (N): Set if the result is negative.
    uint8_t c : 1;  // CARRY FLAG (C): Set if there was a carry in an addition.
    uint8_t i : 1;  // INTERRUPT FLAG (I): Enables or disables interrupts.
    uint8_t v : 1;  // OVERFLOW FLAG (V): Set if an operation causes an overflow.
    uint8_t h : 1;  // HALT FLAG (H): Set to stop the CPU.
} status = {0}; // We start with all flags at 0.


/*
==============================================================================
//                                                                          //
//        4: THE INSTRUCTION SET (ISA)                                      //
//                                                                          //
==============================================================================

*   Our CPU understands a limited set of commands, called an ISA.
*   Each instruction is implemented as a C function.

*/

// --- Prototypes of the functions that implement each instruction ---
void st(uint8_t reg, uint16_t data);   // Store: Save to memory
void ld(uint8_t reg, uint16_t data);   // Load: Load from memory
void add(uint8_t reg, uint16_t data);  // Add: Add
void br(uint8_t reg, uint16_t data);   // Branch: Unconditional jump
void bz(uint8_t reg, uint16_t data);   // Branch if Zero: Jump if Z=1
void clr(uint8_t reg, uint16_t data);  // Clear: Set a register to zero
void dec(uint8_t reg, uint16_t data);  // Decrement: Subtract 1 from a register

// --- Special instructions (no operands) ---
void halt(uint8_t reg, uint16_t data); // Stop the CPU
void ei(uint8_t reg, uint16_t data);   // Enable Interrupts
void di(uint8_t reg, uint16_t data);   // Disable Interrupts


/*
==============================================================================
//                                                                          //
//        5: THE CONTROL UNIT (CU)                                          //
//                                                                          //
==============================================================================

*   The Control Unit is the one that "directs the orchestra". It decides which
*   instruction to execute. Here we simulate it with "tables of function pointers".
*   It is an efficient way to call the correct function according to the
*   instruction code.

*/

// --- Normal instruction table ---
void (*iset[])(uint8_t, uint16_t) = {st, ld, add, br, bz, clr, dec};
char *iset_names[] = {"st", "ld", "add", "br", "bz", "clr", "dec"};

// --- Extended instruction table ---
void (*ext[])(uint8_t, uint16_t) = {halt, ei, di};
char *ext_names[] = {"halt", "ei", "di"};


/*
==============================================================================
//                                                                          //
//        6: INSTRUCTION IMPLEMENTATION                                     //
//                                                                          //
==============================================================================

*   Here is the logic of what each instruction does.

*/

// ST (Store): Stores the content of a register (ACC or X) at a memory address.
void st(uint8_t reg, uint16_t ea) {
    mem[ea] = (reg ? acc : x); // If reg=1, use ACC; if reg=0, use X.
}
 
// LD (Load): Loads a value from memory into a register (ACC or X).
void ld(uint8_t reg, uint16_t ea) {
    if (reg) acc = mem[ea];
    else     x = mem[ea];
}

// ADD: Adds a value from memory to the ACC or X register.
void add(uint8_t reg, uint16_t ea) {
    if (reg) acc += mem[ea];
    else     x += mem[ea];
}

// BR (Branch): Unconditionally jumps to a new address (changes the PC).
void br(uint8_t reg, uint16_t ea) {
    (void)reg; // We don't use the register here.
    pc = ea - 1; // We subtract 1 because the main loop always does pc++.
}

// BZ (Branch if Zero): Jumps to an address only if the Z flag is set.
void bz(uint8_t reg, uint16_t ea) {
    (void)reg;
    if (status.z) pc = ea - 1;
}

// CLR (Clear): Sets the ACC or X register to zero.
void clr(uint8_t reg, uint16_t ea) {
    (void)ea; // We don't use the address here.
    if (reg) acc = 0;
    else     x = 0;
}

// DEC (Decrement): Subtracts 1 from a register and updates the Z flag if the result is 0.
void dec(uint8_t reg, uint16_t ea) {
    (void)ea;
    if (reg) {
        acc--;
        status.z = (acc == 0);
    } else {
        x--;
        status.z = (x == 0);
    }
}

// HALT: Sets the H flag to stop the CPU.
void halt(uint8_t reg, uint16_t ea) {
    (void)reg; (void)ea;
    status.h = 1;
}

// EI/DI: Enable or disable interrupts.
void ei(uint8_t reg, uint16_t ea) { (void)reg; (void)ea; status.i = 1; }
void di(uint8_t reg, uint16_t ea) { (void)reg; (void)ea; status.i = 0; }


/*
==============================================================================
//                                                                          //
//        7: THE INSTRUCTION CYCLE (FETCH-DECODE-EXECUTE)                   //
//                                                                          //
==============================================================================

*   This is the heart of the CPU. An infinite loop that repeats three steps:
*   1. FETCH:   Get the next instruction from memory (pointed to by PC).
*   2. DECODE:  Interpret what that instruction means.
*   3. EXECUTE: Perform the corresponding operation.

*/

void loop() {
    while (!status.h) { // Repeat as long as the CPU is not halted (H=0)

        // --- 1. FETCH PHASE ---
        uint16_t inst = mem[pc]; // We read the 16-bit word from memory.

        // --- 2. DECODE PHASE ---
        // We extract the fields of the instruction to understand it.
        // Format: [OP | REG | DIRM | CD]
        uint8_t op   = (inst >> 9) & 0x7;
        uint8_t reg  = (inst >> 8) & 0x1;
        uint8_t dirm = (inst >> 6) & 0x3;
        uint16_t cd   = inst & 0x003F;

        // We check if it is a special instruction (HALT, EI, DI).
        uint8_t is_extended = (((inst & 0xF000) == 0xE000) || ((inst & 0x0F00) == 0x0E00));
        if (is_extended) {
            op = 7 + (inst & 0x3); // Special operation code.
        }

        // --- 3. CALCULATION OF THE EFFECTIVE ADDRESS (EA) ---
        // Depending on the addressing mode (dirm), the final address
        // can be direct, indirect or indexed.
        uint16_t ea = cd;
        if (dirm & 0x1) ea = mem[cd];      // Indirect: the address is in mem[cd]
        if (dirm & 0x2) ea = mem[ea + x];  // Indexed: the X register is added

        // --- Debugging information (to see what is happening) ---
        printf("\n---------------------------------------------------\n");
        printf("PC=%03x  INST=%04x\n", pc, inst);
        printf("DECODE: op=%x reg=%x dirm=%x cd=%x -> EA=%x\n", op, reg, dirm, cd, ea);

        // --- 4. EXECUTE PHASE ---
        if (op >= 7) { // Extended instruction
            uint8_t which = op - 7;
            printf("-> EXECUTE EXT: %s\n", ext_names[which]);
            ext[which](reg, ea);
        } else { // Normal instruction
            printf("-> EXECUTE: %s (reg=%x, ea=%x)\n", iset_names[op], reg, ea);
            iset[op](reg, ea);
        }

        // --- 5. ADVANCE TO THE NEXT INSTRUCTION ---
        pc++;

        // --- Show CPU status after execution ---
        printf("STATUS: ACC=%04x  X=%04x  PC=%03x  [Z=%d H=%d]\n", acc, x, pc, status.z, status.h);
        getchar(); // Pause to go step by step.
    }
    printf("\n=== CPU HALTED ===\n");
}


/*
==============================================================================
//                                                                          //
//        8: THE PROGRAM TO EXECUTE                                         //
//                                                                          //
==============================================================================

*   Now, we are going to "load" a program into our CPU's memory.
*   The program will sum the numbers from 5 to 1 (5+4+3+2+1 = 15).

*/

int main() {
    // --- We define the memory addresses that the program will use ---
    const uint16_t TEMP = 32, FIVE = 33, RESULT = 34;

    // --- Program code in assembler (translated to numbers) ---
    uint16_t program_sum_1_to_5[] = {
        // addr | instruction    | comment
        // -------------------------------------------------------------------
        /* 0 */ 0x0B00,          // CLR ACC        ; ACC = 0
        /* 1 */ 0x0221,          // LD  X, [FIVE]  ; X = mem[33] (which is 5)
        /* 2 */ 0x0020,          // ST  X, [TEMP]  ; mem[32] = X (we save X temporarily)
        /* 3 */ 0x0520,          // ADD ACC,[TEMP] ; ACC = ACC + mem[32]
        /* 4 */ 0x0C00,          // DEC X          ; X = X - 1, if X==0, Z=1
        /* 5 */ 0x0907,          // BZ  7          ; If Z=1 (X was 0), jump to address 7
        /* 6 */ 0x0702,          // BR  2          ; Return to address 2 to continue adding
        /* 7 */ 0x0122,          // ST  ACC,[RESULT]; mem[34] = ACC (save the final result)
        /* 8 */ 0x0E00           // HALT           ; Stops the CPU
    };

    // --- We load the program and data into the simulated memory ---
    int program_size = sizeof(program_sum_1_to_5) / sizeof(uint16_t);
    for (int i = 0; i < program_size; i++) {
        mem[i] = program_sum_1_to_5[i];
    }

    mem[FIVE]   = 5;  // Initial data
    mem[RESULT] = 0;  // The result will be stored here

    // --- We launch the execution! ---
    loop();

    // --- We show the final result ---
    printf("\nFinal result (mem[%u]) = %u\n", RESULT, mem[RESULT]);
    return 0;
}