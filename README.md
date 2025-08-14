# Mark-and-Sweep Garbage Collection Simulator

This project implements a mark-and-sweep garbage collector for a simple programming language called "Snek". The demo provides an interactive visualization of how garbage collection works.

## Overview

The garbage collector uses the classic three-phase mark-and-sweep algorithm:

1. **Mark Phase**: Marks all objects reachable from stack frames as live
2. **Trace Phase**: Uses tricolor abstraction to traverse object references and mark transitively reachable objects
3. **Sweep Phase**: Frees unmarked objects and compacts the object list

## Supported Object Types

- **Integer**: Simple integer values
- **Float**: Floating-point numbers
- **String**: Null-terminated character strings
- **Vector3**: 3D vectors containing three object references
- **Array**: Dynamic arrays of object references

## Building and Running

### Compile the demo:
```bash
gcc -o gc_demo main.c sneknew.c snekobject.c stack.c vm.c -I.
```

### Run the interactive demo:
```bash
./gc_demo
```

## What the Demo Shows

The interactive demo will:

1. **Initialize** a virtual machine with empty object pool and frame stack
2. **Create Objects** - Randomly generates various Snek objects (integers, strings, vectors, arrays)
3. **Create Stack Frames** - Shows how objects are referenced by different stack frames
4. **Mark Phase** - Marks all objects directly referenced by stack frames
5. **Trace Phase** - Follows object references to mark transitively reachable objects
6. **Sweep Phase** - Frees all unmarked objects and shows memory reclamation
7. **Frame Management** - Demonstrates what happens when frames are popped
8. **Final Cleanup** - Shows complete memory cleanup

## Key Features

- **Color-coded output** showing marked vs unmarked objects
- **Step-by-step execution** with user prompts
- **Visual representation** of object references and frame stack
- **Memory statistics** showing objects created, marked, and freed
- **Interactive progression** through each garbage collection phase

## Understanding the Output

- 🟢 **GREEN**: Live/marked objects and creation messages
- 🔴 **RED**: Dead/unmarked objects and deletion messages
- 🔵 **BLUE**: Stack frame information
- 🟡 **YELLOW**: VM state and statistics
- 🟣 **MAGENTA**: User interaction prompts
- 🔶 **CYAN**: Section headers

Press Enter at each prompt to advance through the demonstration.

## File Structure

- `main.c` - Interactive garbage collection demo
- `vm.c/vm.h` - Virtual machine and GC implementation
- `snekobject.c/snekobject.h` - Object type definitions and operations
- `sneknew.c/sneknew.h` - Object creation factory functions
- `stack.c/stack.h` - Dynamic stack implementation

## Learning Goals

This demo helps visualize:
- How garbage collection identifies reachable vs unreachable objects
- The relationship between stack frames and object lifetimes
- How complex objects with references are traced
- The memory reclamation process
- Performance characteristics of mark-and-sweep collection
