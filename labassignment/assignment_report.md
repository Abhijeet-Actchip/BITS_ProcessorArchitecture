# Processor Architecture Lab Assignment Report (RISC-V RV32IM)

## Problem Statement
An embedded system processes sensor data stored in an array (`sensorData`), performing arithmetic operations, conditional threshold checks, and memory read/write operations to count samples exceeding a threshold (`exceedCount`), generate a processed output array (`processedData`), and compute the sum (`totalProcessedSum`).

---

## Task 1: Compilation (RV32IM) and Execution on QEMU + GDB

### Source Code
Implemented in `src/main.c` with `startup/startup.s` and `linker/linker.ld`.

- Input array: `sensorData[8] = {25, 60, 45, 80, 15, 95, 50, 70}`
- Threshold: `SENSOR_THRESHOLD = 50`
- Arithmetic: `scaledVal = (rawVal * 2) + 10`
- Condition: If `rawVal > 50`, increment `localExceed` and store `scaledVal - 50`; otherwise store `scaledVal`.

### Build Commands (`-O0` and `-O2`)
```bash
source ~/riscv/env_riscv.sh

# Unoptimized (-O0)
$CC -march=rv32im -mabi=ilp32 -g -O0 -nostdlib -Wl,--no-warn-rwx-segments \
    -T linker/linker.ld startup/startup.s src/main.c -o build/main.elf

# Optimized (-O2)
$CC -march=rv32im -mabi=ilp32 -g -O2 -nostdlib -Wl,--no-warn-rwx-segments \
    -T linker/linker.ld startup/startup.s src/main.c -o build/main_O2.elf

# Generate interleaved disassembly
$OBJDUMP -d -S build/main_O0.elf > build/main_O0.lst
$OBJDUMP -d -S build/main_O2.elf > build/main_O2.lst
```

### QEMU & GDB Execution Output
**Terminal 1 (QEMU):**
```bash
qemu-system-riscv32 -machine virt -nographic -bios none -kernel build/main.elf -S -gdb tcp:127.0.0.1:1234
```

**Terminal 2 (GDB) — Observed Output (`-O0` and `-O2` match identically):**
```text
(gdb) target remote localhost:1234
0x00001000 in ?? ()
(gdb) break main
Breakpoint 1 at 0x80000130: file src/main.c, line 56.
(gdb) continue
Breakpoint 1, main () at src/main.c:56
56	    ProcessSensorSamples(sensorData, processedData, NUM_SAMPLES, SENSOR_THRESHOLD);
(gdb) break hang
Breakpoint 2 at 0x8000000c: file startup/startup.s, line 9.
(gdb) continue
Breakpoint 2, hang () at startup/startup.s:9
9	    j hang
(gdb) print sensorData
$1 = {25, 60, 45, 80, 15, 95, 50, 70}
(gdb) print processedData
$2 = {60, 80, 100, 120, 40, 150, 110, 100}
(gdb) print exceedCount
$3 = 4
(gdb) print totalProcessedSum
$4 = 760
```

---

## Task 2: RISC-V Assembly Instruction Identification

From `build/main_O2.lst` inside `ProcessSensorSamples.constprop.0` (`0x80000010`–`0x8000008c`):

| Category | Instruction(s) | Address | Purpose in Program |
| :--- | :--- | :--- | :--- |
| **Load** | `lw a2, 0(a4)` | `0x80000050` | Load `rawVal = inputArr[i]` |
| **Load** | `lw a5, 0(a3)` | `0x80000038`, `0x80000068` | Re-read `outputArr[i]` (due to `volatile`) for `localSum` |
| **Store** | `sw a0, 0(a3)` / `sw a5, 0(a3)` | `0x80000034` / `0x80000064` | Store `scaledVal - 50` or `scaledVal` into `outputArr[i]` |
| **Store** | `sw a6, 240(a5)` / `sw a1, 236(a5)` | `0x80000080` / `0x80000088` | Write `exceedCount` and `totalProcessedSum` globals |
| **Arithmetic** | `addi a5, a2, 5` | `0x80000054` | Add `OFFSET_VALUE / 2` before shift |
| **Arithmetic** | `slli a5, a5, 0x1` | `0x80000058` | Multiply by `GAIN_FACTOR` (`2`) via left shift |
| **Arithmetic** | `addi a0, a5, -50` | `0x8000005c` | Compute `scaledVal - threshold` |
| **Arithmetic** | `add a1, a1, a5` | `0x80000048`, `0x80000074` | Accumulate `localSum += outputArr[i]` |
| **Arithmetic** | `addi a4, a4, 4` / `addi a3, a3, 4` | `0x8000003c`, `0x80000044` | Advance array pointers (`i++`) |
| **Branch** | `blt a7, a2, 80000034` | `0x80000060` | Conditional check `if (threshold < rawVal)` |
| **Branch** | `bne a4, t1, 80000050` | `0x80000078` | Loop-back branch `i < count` |
| **Branch** | `beq a4, t1, 8000007c` | `0x8000004c` | Loop exit check on `then` path |

---

## Task 3: Data Hazards (RAW Dependencies, Forwarding, and Stalls)

1. **Load-Use RAW Hazard (1-cycle stall required):**
   - Producer: `0x80000050: lw a2, 0(a4)`
   - Consumer: `0x80000054: addi a5, a2, 5`
   - Mitigation: Hardware interlock inserts **1 stall cycle**; `MEM/WB -> EX` forwarding delivers `a2` at the start of `EX`.
2. **ALU-to-ALU RAW Hazards (Resolved by Forwarding, 0 stalls):**
   - `0x80000054: addi a5, a2, 5` -> `0x80000058: slli a5, a5, 0x1` (`EX/MEM -> EX` forwarding).
   - `0x80000058: slli a5, a5, 0x1` -> `0x8000005c: addi a0, a5, -50` (`EX/MEM -> EX` forwarding).

---

## Task 4: Control Hazards (Branches, Prediction, and Flushing)

1. **Data-dependent threshold branch (`0x80000060: blt a7, a2, 80000034`):**
   - Outcomes for `{25, 60, 45, 80, 15, 95, 50, 70}` vs `50`: `NT, T, NT, T, NT, T, NT, T`.
   - Predict-Not-Taken: 4 mispredictions. 1-bit predictor: 8 mispredictions.
2. **Loop-closing branch (`0x80000078: bne a4, t1, 80000050`):**
   - Taken 7 times, Not-Taken 1 time (exit). BTFN or 2-bit predictor achieves 7/8 accuracy (only 1 flush on exit).

---

## Task 5: Structural Hazards (Shared Memory Conflict)

In a unified (Von Neumann) memory pipeline, `IF` (instruction fetch) and `MEM` (`lw`/`sw`) contend for the single memory port in the same cycle, stalling `IF` by 1 cycle. A modified Harvard L1 architecture (separate I-cache and D-cache) eliminates this structural hazard.

---

## Task 6: Five-Stage Pipeline Timing Diagram (`-O2` Loop Body)

| Instruction | C1 | C2 | C3 | C4 | C5 | C6 | C7 | C8 | C9 | C10 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `lw a2, 0(a4)` | IF | ID | EX | MEM | WB | | | | | |
| `addi a5, a2, 5` | | IF | ID | `**` | EX | MEM | WB | | | |
| `slli a5, a5, 1` | | | IF | `**` | ID | EX | MEM | WB | | |
| `addi a0, a5, -50` | | | | | IF | ID | EX | MEM | WB | |
| `blt a7, a2, 0x80000034` | | | | | | IF | ID | EX | MEM | WB |

---

## Task 7: `-O0` vs `-O2` Comparison

| Metric / Feature | Unoptimized (`-O0`) | Optimized (`-O2`) |
| :--- | :--- | :--- |
| **`ProcessSensorSamples` instructions** | 72 instructions | 32 instructions |
| **Stack frame** | 64-byte frame; spills all locals | 0-byte frame; all locals in registers |
| **Array indexing** | `i * 4` (`slli`) + `add` every access | Pointer bumping (`addi a4, a4, 4`) |
| **Arithmetic `(rawVal * 2) + 10`** | `(rawVal + 5) << 1` with stack traffic | `(rawVal + 5) << 1` in registers |

---

## Task 8: Code Modifications to Improve ILP

Three concrete C-level modifications address the hazards observed in `build/main_O2.lst`:

1. **Remove the redundant memory reload (`localSum += outputArr[i]`):**
   - **Why:** Because `outputArr` is `volatile`, `-O2` is forced to emit `lw a5, 0(a3)` right after `sw ..., 0(a3)` on every iteration.
   - **Fix:** Hold the value in a local register variable (`outVal`) before storing:
     ```c
     int32_t outVal = (rawVal > threshold) ? (scaledVal - threshold) : scaledVal;
     outputArr[i] = outVal;
     localSum += outVal;
     ```
     This removes 8 unnecessary `lw` instructions and their data dependencies.

2. **Use branchless arithmetic to eliminate the `blt` control hazard:**
   - **Why:** `if (rawVal > threshold)` compiles to `blt a7, a2, ...`, which mispredicts frequently on alternating sensor values.
   - **Fix:** Replace the `if-else` with `slt`-based arithmetic (similar to `branch_reduced` in `Exp_6 and 7.PDF`):
     ```c
     int32_t isExceed = (rawVal > threshold);
     localExceed += isExceed;
     int32_t outVal = scaledVal - (isExceed * threshold);
     ```
     This removes the data-dependent conditional branch and its pipeline flushes.

3. **Unroll the loop 2x to hide load-use RAW stalls:**
   - **Why:** In `-O2`, `lw a2, 0(a4)` is immediately followed by `addi a5, a2, 5`, causing a 1-cycle load-use stall every iteration.
   - **Fix:** Load two independent samples per iteration (`raw0 = inputArr[i]; raw1 = inputArr[i + 1];`) before computing `scaled0` and `scaled1` (the same scheduling principle as `scheduled_kernel` in `lab3/src/main.c`), filling the load-use delay slot with independent work and improving ILP.
