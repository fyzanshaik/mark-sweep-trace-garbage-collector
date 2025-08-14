# Complete Guide to Mark-and-Sweep Garbage Collection

## Table of Contents
1. [Introduction to Garbage Collection](#introduction-to-garbage-collection)
2. [Why Garbage Collection?](#why-garbage-collection)
3. [Mark-and-Sweep Algorithm](#mark-and-sweep-algorithm)
4. [C Programming Fundamentals](#c-programming-fundamentals)
5. [Project Structure](#project-structure)
6. [Data Structures Deep Dive](#data-structures-deep-dive)
7. [Line-by-Line Code Analysis](#line-by-line-code-analysis)
8. [Execution Flow](#execution-flow)
9. [Memory Management](#memory-management)

## Introduction to Garbage Collection

Garbage collection is an automatic memory management feature that automatically reclaims memory that is no longer being used by a program. In languages without garbage collection (like C), programmers must manually allocate and deallocate memory, which can lead to:

- **Memory leaks**: Allocated memory that is never freed
- **Dangling pointers**: Pointers to memory that has been freed
- **Double free errors**: Attempting to free the same memory twice

## Why Garbage Collection?

### Problems Without Garbage Collection

```c
// Example of memory leak in C
int* create_array() {
    int* arr = malloc(100 * sizeof(int));  // Allocate memory
    return arr;
    // If caller forgets to call free(arr), memory is leaked!
}
```

### Benefits of Garbage Collection

1. **Automatic Memory Management**: No need for manual malloc/free
2. **Prevention of Memory Leaks**: Automatically reclaims unused memory
3. **Safety**: Prevents dangling pointer errors
4. **Productivity**: Developers focus on logic, not memory management

## Mark-and-Sweep Algorithm

Mark-and-sweep is one of the oldest and most fundamental garbage collection algorithms. It works in three phases:

### Phase 1: Mark
- Start from "root objects" (objects directly referenced by the program)
- Mark all reachable objects as "live"
- Use a traversal algorithm to follow references

### Phase 2: Trace (Optional Enhancement)
- Follow references from marked objects
- Mark transitively reachable objects
- Implements tricolor abstraction (white=unmarked, gray=marked but not processed, black=marked and processed)

### Phase 3: Sweep
- Scan through all objects in the heap
- Free all unmarked objects
- Reset marks for next collection cycle

## C Programming Fundamentals

Before diving into the code, let's review essential C concepts used in this project:

### Memory Management
```c
// Allocating memory
void* malloc(size_t size);        // Allocate 'size' bytes
void* calloc(size_t num, size_t size);  // Allocate and zero-initialize
void free(void* ptr);             // Free allocated memory
void* realloc(void* ptr, size_t new_size);  // Resize allocation
```

### Pointers and Structures
```c
// Structure definition
typedef struct {
    int value;
    char* name;
} example_t;

// Pointer access
example_t* obj = malloc(sizeof(example_t));
obj->value = 42;        // Arrow notation for pointer access
(*obj).value = 42;      // Equivalent to above
```

### Enums and Unions
```c
// Enum for type identification
typedef enum {
    TYPE_A,
    TYPE_B
} type_t;

// Union for storing different data types
typedef union {
    int int_val;
    float float_val;
} data_t;
```

## Project Structure

```
mark-sweep/
├── main.c          # Interactive demo program
├── vm.h/.c         # Virtual machine and GC implementation
├── snekobject.h/.c # Object type definitions and operations
├── sneknew.h/.c    # Object creation factory functions
├── stack.h/.c      # Dynamic stack implementation
└── doc.md          # This documentation file
```

## Data Structures Deep Dive

### Stack Implementation (`stack.h` and `stack.c`)

The stack is a fundamental data structure used throughout the project for managing objects, frames, and the gray object list during tracing.

#### Stack Structure Definition (`stack.h` lines 6-10)
```c
typedef struct Stack {
    size_t count;      // Current number of elements
    size_t capacity;   // Maximum capacity before reallocation
    void **data;       // Array of void pointers (generic storage)
} stack_t;
```

**Explanation:**
- `size_t`: Unsigned integer type for sizes/counts
- `void **data`: Double pointer - array of generic pointers
- This allows storing pointers to any type of object

#### Stack Creation (`stack.c` lines 48-62)
```c
stack_t *stack_new(size_t capacity) {
    stack_t *stack = malloc(sizeof(stack_t));  // Allocate stack structure
    if (stack == NULL) {
        return NULL;  // Handle allocation failure
    }

    stack->count = 0;        // Initially empty
    stack->capacity = capacity;
    stack->data = malloc(stack->capacity * sizeof(void *));  // Allocate pointer array
    if (stack->data == NULL) {
        free(stack);         // Clean up on failure
        return NULL;
    }

    return stack;
}
```

**Line-by-line breakdown:**
- Line 49: `malloc(sizeof(stack_t))` allocates memory for the stack structure itself
- Line 50-52: Check if allocation failed (malloc returns NULL on failure)
- Line 54-55: Initialize count to 0 and set capacity
- Line 56: Allocate array to hold `capacity` number of void pointers
- Line 57-60: If array allocation fails, free the structure and return NULL
- Line 62: Return pointer to successfully created stack

#### Stack Push Operation (`stack.c` lines 6-18)
```c
void stack_push(stack_t *stack, void *obj) {
    if (stack->count == stack->capacity) {  // Stack is full
        stack->capacity *= 2;               // Double the capacity
        stack->data = realloc(stack->data, stack->capacity * sizeof(void *));
        if (stack->data == NULL) {
            exit(1);  // Fatal error - cannot continue
        }
    }

    stack->data[stack->count] = obj;  // Store the object pointer
    stack->count++;                   // Increment count
    return;
}
```

**Dynamic resizing explanation:**
- Line 7: Check if stack is at capacity
- Line 8: Double the capacity (exponential growth for efficiency)
- Line 9: `realloc` resizes the existing array, copying old data
- Line 10-12: Exit if reallocation fails (this is harsh but simple)
- Line 15-16: Add new element and update count

#### Stack Pop Operation (`stack.c` lines 20-28)
```c
void *stack_pop(stack_t *stack) {
    if (stack->count == 0) {  // Empty stack
        return NULL;
    }

    stack->count--;                      // Decrease count first
    return stack->data[stack->count];    // Return last element
}
```

**Why decrement first?**
- If count is 3, valid indices are 0, 1, 2
- After decrement, count becomes 2
- `stack->data[2]` returns the last element
- Element is not actually removed from array, just "forgotten"

### Object System (`snekobject.h`)

#### Object Kind Enumeration (`snekobject.h` lines 14-20)
```c
typedef enum SnekObjectKind {
    INTEGER,   // Simple integer value
    FLOAT,     // Floating-point number
    STRING,    // Null-terminated string
    VECTOR3,   // 3D vector with x,y,z components
    ARRAY,     // Dynamic array of object references
} snek_object_kind_t;
```

**Enum explanation:**
- Enums in C are integer constants starting from 0
- `INTEGER = 0, FLOAT = 1, STRING = 2, ...`
- Used in switch statements to handle different object types

#### Object Data Union (`snekobject.h` lines 22-28)
```c
typedef union SnekObjectData {
    int v_int;                    // For INTEGER objects
    float v_float;                // For FLOAT objects
    char *v_string;               // For STRING objects
    snek_vector_t v_vector3;      // For VECTOR3 objects
    snek_array_t v_array;         // For ARRAY objects
} snek_object_data_t;
```

**Union explanation:**
- Union stores only one value at a time
- All members share the same memory location
- Size equals the largest member
- `obj->data.v_int` accesses integer value if object kind is INTEGER

#### Main Object Structure (`snekobject.h` lines 30-35)
```c
typedef struct SnekObject {
    bool is_marked;                    // GC marking flag
    snek_object_kind_t kind;           // Object type identifier
    snek_object_data_t data;           // Actual object data
} snek_object_t;
```

**Structure members:**
- `is_marked`: Boolean flag used by garbage collector
- `kind`: Tells us which union member is valid
- `data`: The actual object data (union)

### Complex Object Types

#### Vector3 Structure (`snekobject.h` lines 9-13)
```c
typedef struct {
    snek_object_t *x;  // Pointer to X component object
    snek_object_t *y;  // Pointer to Y component object
    snek_object_t *z;  // Pointer to Z component object
} snek_vector_t;
```

**Reference semantics:**
- Each component is a pointer to another Snek object
- This creates reference relationships that GC must track
- A Vector3 keeps its components alive

#### Array Structure (`snekobject.h` lines 4-7)
```c
typedef struct {
    size_t size;                 // Number of elements
    snek_object_t **elements;    // Array of object pointers
} snek_array_t;
```

**Dynamic array:**
- `size`: Number of elements in the array
- `elements`: Pointer to array of object pointers
- Double pointer: `**elements` means "pointer to array of pointers"

## Line-by-Line Code Analysis

### Object Creation (`sneknew.c`)

#### Base Object Creation (`sneknew.c` lines 7-18)
```c
snek_object_t *_new_snek_object(vm_t *vm) {
    snek_object_t *obj = calloc(1, sizeof(snek_object_t));  // Allocate and zero
    if (obj == NULL) {
        return NULL;  // Allocation failed
    }

    obj->is_marked = false;  // Initially unmarked (white in tricolor)

    vm_track_object(vm, obj);  // Register with VM for GC

    return obj;
}
```

**Key points:**
- `calloc` allocates and initializes to zero (unlike `malloc`)
- All objects start unmarked
- `vm_track_object` adds object to VM's object list for tracking

#### String Object Creation (`sneknew.c` lines 75-93)
```c
snek_object_t *new_snek_string(vm_t *vm, char *value) {
    snek_object_t *obj = _new_snek_object(vm);  // Create base object
    if (obj == NULL) {
        return NULL;
    }

    int len = strlen(value);        // Get string length
    char *dst = malloc(len + 1);    // Allocate space (+1 for null terminator)
    if (dst == NULL) {
        free(obj);                  // Clean up object on failure
        return NULL;
    }

    strcpy(dst, value);             // Copy string data

    obj->kind = STRING;             // Set object type
    obj->data.v_string = dst;       // Store string pointer
    return obj;
}
```

**Memory management:**
- Creates separate allocation for string data
- Must free both object and string data during cleanup
- `strcpy` copies null-terminated string

#### Vector3 Creation (`sneknew.c` lines 45-62)
```c
snek_object_t *new_snek_vector3(vm_t *vm, snek_object_t *x, snek_object_t *y,
                                snek_object_t *z) {
    if (x == NULL || y == NULL || z == NULL) {  // Validate inputs
        return NULL;
    }

    snek_object_t *obj = _new_snek_object(vm);
    if (obj == NULL) {
        return NULL;
    }

    obj->kind = VECTOR3;
    obj->data.v_vector3 = (snek_vector_t){.x = x, .y = y, .z = z};  // C99 compound literal

    return obj;
}
```

**C99 compound literal:**
- `(snek_vector_t){.x = x, .y = y, .z = z}` creates struct value inline
- `.x = x` is designated initializer syntax
- Creates references to existing objects

### Virtual Machine (`vm.h` and `vm.c`)

#### VM Structure (`vm.h` lines 5-11)
```c
typedef struct VirtualMachine {
    stack_t *frames;    // Stack of stack frames
    stack_t *objects;   // All objects for GC tracking
} vm_t;
```

#### Stack Frame Structure (`vm.h` lines 13-15)
```c
typedef struct StackFrame {
    stack_t *references;  // Objects referenced by this frame
} frame_t;
```

**Two-level structure:**
- VM contains stack of frames
- Each frame contains stack of object references
- This models program execution with local variables

#### VM Creation (`vm.c` lines 109-118)
```c
vm_t *vm_new() {
    vm_t *vm = malloc(sizeof(vm_t));
    if (vm == NULL) {
        return NULL;
    }

    vm->frames = stack_new(8);    // Initial capacity of 8 frames
    vm->objects = stack_new(8);   // Initial capacity of 8 objects
    return vm;
}
```

#### Object Tracking (`vm.c` lines 154-156)
```c
void vm_track_object(vm_t *vm, snek_object_t *obj) {
    stack_push(vm->objects, obj);  // Add to VM's object list
}
```

**Simple but crucial:**
- Every created object must be tracked by VM
- Enables GC to find all objects during sweep phase

#### Frame Management (`vm.c` lines 136-152)
```c
frame_t *vm_new_frame(vm_t *vm) {
    frame_t *frame = malloc(sizeof(frame_t));      // Allocate frame
    frame->references = stack_new(8);              // Create reference stack

    vm_frame_push(vm, frame);                      // Add to VM's frame stack
    return frame;
}

void vm_frame_push(vm_t *vm, frame_t *frame) {
    stack_push(vm->frames, frame);                 // Push onto frame stack
}

frame_t *vm_frame_pop(vm_t *vm) {
    return stack_pop(vm->frames);                  // Pop from frame stack
}
```

**Frame lifecycle:**
1. Create frame with `vm_new_frame`
2. Add object references with `frame_reference_object`
3. Pop frame with `vm_frame_pop`
4. Free frame with `frame_free`

#### Reference Management (`vm.c` lines 100-102)
```c
void frame_reference_object(frame_t *frame, snek_object_t *obj) {
    stack_push(frame->references, obj);  // Add reference to frame
}
```

### Garbage Collection Implementation

#### Main GC Function (`vm.c` lines 4-7)
```c
void vm_collect_garbage(vm_t *vm) {
    mark(vm);    // Phase 1: Mark roots
    trace(vm);   // Phase 2: Trace references
    sweep(vm);   // Phase 3: Free unmarked objects
}
```

**Three-phase structure:**
- Each phase has distinct responsibility
- Order is crucial: mark → trace → sweep

#### Mark Phase (`vm.c` lines 20-28)
```c
void mark(vm_t *vm) {
    for (size_t i = 0; i < vm->frames->count; i++) {          // For each frame
        frame_t *frame = vm->frames->data[i];                 // Get frame
        for (size_t j = 0; j < frame->references->count; j++) { // For each reference
            snek_object_t *obj = frame->references->data[j];   // Get object
            obj->is_marked = true;                             // Mark as reachable
        }
    }
}
```

**Nested loops explanation:**
- Outer loop: Iterate through all stack frames
- Inner loop: Iterate through all references in current frame
- Direct assignment: `obj->is_marked = true` marks object as live

#### Trace Phase (`vm.c` lines 30-47)
```c
void trace(vm_t *vm) {
    stack_t *gray_objects = stack_new(8);  // Create gray object stack
    if (gray_objects == NULL) {
        return;  // Handle allocation failure gracefully
    }

    // Get previously marked objects (roots)
    for (int i = 0; i < vm->objects->count; i++) {
        snek_object_t *obj = vm->objects->data[i];
        if (obj->is_marked) {
            stack_push(gray_objects, obj);  // Add to gray stack
        }
    }

    // Process gray objects until none remain
    while (gray_objects->count > 0) {
        trace_blacken_object(gray_objects, stack_pop(gray_objects));
    }

    stack_free(gray_objects);  // Clean up temporary stack
}
```

**Tricolor abstraction:**
- **White**: Unmarked objects (potentially garbage)
- **Gray**: Marked but not processed (in gray_objects stack)
- **Black**: Marked and processed (removed from gray_objects)

#### Object Blackening (`vm.c` lines 61-79)
```c
void trace_blacken_object(stack_t *gray_objects, snek_object_t *ref) {
    snek_object_t *obj = ref;

    switch (obj->kind) {
    case INTEGER:
    case FLOAT:
    case STRING:
        break;  // No references to follow
    case VECTOR3: {
        snek_vector_t vec = obj->data.v_vector3;
        trace_mark_object(gray_objects, vec.x);  // Mark X component
        trace_mark_object(gray_objects, vec.y);  // Mark Y component
        trace_mark_object(gray_objects, vec.z);  // Mark Z component
        break;
    }
    case ARRAY: {
        for (size_t i = 0; i < obj->data.v_array.size; i++) {
            trace_mark_object(gray_objects, obj->data.v_array.elements[i]);
        }
        break;
    }
    }
}
```

**Object-specific tracing:**
- Simple types (INT, FLOAT, STRING): No references to follow
- VECTOR3: Mark all three component objects
- ARRAY: Mark all element objects
- This ensures transitive closure of reachability

#### Reference Marking (`vm.c` lines 81-88)
```c
void trace_mark_object(stack_t *gray_objects, snek_object_t *obj) {
    if (obj == NULL || obj->is_marked) {  // Skip if null or already marked
        return;
    }

    stack_push(gray_objects, obj);  // Add to gray stack for processing
    obj->is_marked = true;          // Mark as reachable
}
```

**Marking protocol:**
- Check for null pointers and already-marked objects
- Add newly marked objects to gray stack
- Set marked flag immediately

#### Sweep Phase (`vm.c` lines 9-18)
```c
void sweep(vm_t *vm) {
    if (!vm) return;  // Safety check
    for (size_t i = 0; i < vm->objects->count; i++) {
        snek_object_t *obj = (snek_object_t *)vm->objects->data[i];
        if (obj) {
            if (obj->is_marked) {
                obj->is_marked = false;  // Reset for next cycle
                continue;                // Keep this object
            }
            snek_object_free(obj);       // Free unmarked object
            vm->objects->data[i] = NULL; // Mark slot as empty
        }
    }
    stack_remove_nulls(vm->objects);    // Compact the object array
}
```

**Two-phase sweep:**
1. **Free phase**: Free unmarked objects, reset marks on live objects
2. **Compact phase**: Remove NULL entries from object array

### Object Destruction (`snekobject.c`)

#### Object-Specific Cleanup (`snekobject.c` lines 4-24)
```c
void snek_object_free(snek_object_t *obj) {
    switch (obj->kind) {
    case INTEGER:
    case FLOAT:
        break;  // No additional cleanup needed
    case STRING:
        free(obj->data.v_string);  // Free string data
        break;
    case VECTOR3: {
        break;  // Components are separate objects, GC handles them
    }
    case ARRAY: {
        snek_array_t *array = &obj->data.v_array;
        free(array->elements);     // Free element array
        break;
    }
    }

    free(obj);  // Free object structure itself
}
```

**Resource cleanup:**
- STRING: Must free separately allocated string buffer
- ARRAY: Must free element pointer array
- VECTOR3: Components are other Snek objects, handled by GC
- Always free the object structure last

## Execution Flow

### Demo Program Flow (`main.c`)

#### Color Output Macros (`main.c` lines 10-18)
```c
#define RESET "\033[0m"
#define RED "\033[31m"
#define GREEN "\033[32m"
// ... more color definitions
```

**ANSI escape codes:**
- `\033[31m` sets foreground color to red
- `\033[0m` resets to default colors
- Used for visual clarity in demo output

#### Object Creation Simulation (`main.c` lines 87-130)
```c
snek_object_t *create_random_object(vm_t *vm) {
    int type = rand() % 5;  // Random number 0-4

    switch (type) {
    case 0: {
        int value = rand() % 1000;
        printf("  " GREEN "Created:" RESET " Integer(%d)\n", value);
        return new_snek_integer(vm, value);
    }
    // ... other cases
    }
}
```

**Randomization:**
- `rand() % 5` generates random number 0-4
- Each number corresponds to different object type
- Makes each demo run unique and interesting

#### GC Phase Simulation (`main.c` lines 132-170)
```c
void simulate_mark_phase(vm_t *vm) {
    print_separator("MARK PHASE");
    printf("Marking all objects reachable from stack frames...\n\n");

    mark(vm);  // Call actual mark function

    printf("Objects after marking:\n");
    print_vm_state(vm);  // Show current state
}
```

**Educational approach:**
- Explain what will happen
- Execute the actual GC phase
- Show results visually
- This pattern repeats for trace and sweep

## Memory Management

### Allocation Patterns

1. **Object Structure**: `calloc(1, sizeof(snek_object_t))`
2. **String Data**: `malloc(len + 1)` for string content
3. **Array Elements**: `calloc(size, sizeof(snek_object_t*))`
4. **Stacks**: `malloc(capacity * sizeof(void*))`

### Deallocation Responsibilities

- **GC**: Frees object structures and their type-specific data
- **VM**: Frees stacks and frame structures
- **Stack**: Frees internal data array
- **Demo**: No manual memory management required

### Memory Safety

The system prevents common C memory errors:
- **No dangling pointers**: Objects remain valid while referenced
- **No double-free**: Each object freed exactly once
- **No memory leaks**: All objects eventually collected

## Advanced Concepts

### Tricolor Abstraction

The tracing algorithm implements tricolor abstraction:
- **White objects**: Not yet visited (unmarked)
- **Gray objects**: Visited but children not processed (in gray stack)
- **Black objects**: Visited and children processed (removed from gray stack)

This ensures:
- No live objects are missed
- No objects are processed twice
- Clear termination condition

### Stack Frame Modeling

Stack frames represent program execution contexts:
- **Function calls**: Each call creates new frame
- **Local variables**: References stored in current frame
- **Return/exception**: Frame popped, locals become unreachable

### Reference Cycles

The algorithm handles reference cycles correctly:
- If A references B and B references A
- Both marked if either is reachable from root
- Both collected if neither is reachable from root
- Tricolor abstraction prevents infinite loops

## Performance Considerations

### Time Complexity
- **Mark phase**: O(R) where R is number of root references
- **Trace phase**: O(L) where L is number of live objects
- **Sweep phase**: O(N) where N is total number of objects

### Space Complexity
- **Gray stack**: O(L) in worst case
- **Object overhead**: One boolean flag per object
- **No additional space** proportional to heap size

### When to Collect
- After fixed number of allocations
- When heap reaches certain size
- When allocation fails
- This demo: Manual triggering for educational purposes

## Conclusion

This mark-and-sweep implementation demonstrates:
1. **Automatic memory management** through garbage collection
2. **Safe object reference** handling in C
3. **Educational visualization** of complex algorithms
4. **Modular design** with clear separation of concerns

The code provides a solid foundation for understanding garbage collection principles and could be extended with:
- Generational collection
- Concurrent marking
- Write barriers
- Compacting collection

Understanding this implementation provides insight into memory management in higher-level languages like Java, C#, and Python.
