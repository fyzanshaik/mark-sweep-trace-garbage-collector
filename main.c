#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "sneknew.h"
#include "snekobject.h"
#include "vm.h"

// Color codes for pretty output
#define RESET "\033[0m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"
#define WHITE "\033[37m"
#define BOLD "\033[1m"

// Function to print a separator
void print_separator(const char *title) {
  printf("\n" CYAN "════════════════════════════════════════" RESET "\n");
  printf(BOLD CYAN "  %s" RESET "\n", title);
  printf(CYAN "════════════════════════════════════════" RESET "\n");
}

// Function to print object info
void print_object_info(snek_object_t *obj, int index) {
  if (!obj)
    return;

  const char *color = obj->is_marked ? GREEN : RED;
  const char *status = obj->is_marked ? "MARKED" : "UNMARKED";

  printf("  %s[%d]%s ", color, index, RESET);

  switch (obj->kind) {
  case INTEGER:
    printf("Integer(%d) - %s%s%s\n", obj->data.v_int, color, status, RESET);
    break;
  case FLOAT:
    printf("Float(%.2f) - %s%s%s\n", obj->data.v_float, color, status, RESET);
    break;
  case STRING:
    printf("String(\"%s\") - %s%s%s\n", obj->data.v_string, color, status,
           RESET);
    break;
  case VECTOR3:
    printf("Vector3 - %s%s%s\n", color, status, RESET);
    break;
  case ARRAY:
    printf("Array[%zu] - %s%s%s\n", obj->data.v_array.size, color, status,
           RESET);
    break;
  }
}

// Function to print all objects in VM
void print_vm_state(vm_t *vm) {
  printf(YELLOW "VM State: %zu objects total" RESET "\n", vm->objects->count);
  for (size_t i = 0; i < vm->objects->count; i++) {
    snek_object_t *obj = (snek_object_t *)vm->objects->data[i];
    if (obj) {
      print_object_info(obj, i);
    }
  }
}

// Function to print frame references
void print_frame_references(vm_t *vm) {
  printf(BLUE "Stack Frames: %zu frames" RESET "\n", vm->frames->count);
  for (size_t i = 0; i < vm->frames->count; i++) {
    frame_t *frame = (frame_t *)vm->frames->data[i];
    printf("  " BLUE "Frame %zu:" RESET " %zu references\n", i,
           frame->references->count);
    for (size_t j = 0; j < frame->references->count; j++) {
      snek_object_t *obj = (snek_object_t *)frame->references->data[j];
      printf("    -> ");
      print_object_info(obj, -1); // -1 indicates it's a reference, not an index
    }
  }
}

// Function to create random objects
snek_object_t *create_random_object(vm_t *vm) {
  int type = rand() % 5;

  switch (type) {
  case 0: {
    int value = rand() % 1000;
    printf("  " GREEN "Created:" RESET " Integer(%d)\n", value);
    return new_snek_integer(vm, value);
  }
  case 1: {
    float value = (float)(rand() % 10000) / 100.0f;
    printf("  " GREEN "Created:" RESET " Float(%.2f)\n", value);
    return new_snek_float(vm, value);
  }
  case 2: {
    const char *strings[] = {"Hello World",     "Garbage Collection",
                             "Mark and Sweep",  "Memory Management",
                             "Virtual Machine", "Stack Frame"};
    char *str = (char *)strings[rand() % 6];
    printf("  " GREEN "Created:" RESET " String(\"%s\")\n", str);
    return new_snek_string(vm, str);
  }
  case 3: {
    // Create vector with random integers
    snek_object_t *x = new_snek_integer(vm, rand() % 10);
    snek_object_t *y = new_snek_integer(vm, rand() % 10);
    snek_object_t *z = new_snek_integer(vm, rand() % 10);
    printf("  " GREEN "Created:" RESET " Vector3\n");
    return new_snek_vector3(vm, x, y, z);
  }
  case 4: {
    size_t size = (rand() % 5) + 1;
    printf("  " GREEN "Created:" RESET " Array[%zu]\n", size);
    snek_object_t *arr = new_snek_array(vm, size);
    // Fill with some random integers
    for (size_t i = 0; i < size && i < 3; i++) {
      snek_object_t *elem = new_snek_integer(vm, rand() % 100);
      snek_array_set(arr, i, elem);
    }
    return arr;
  }
  }
  return NULL;
}

// Function to simulate mark phase with visualization
void simulate_mark_phase(vm_t *vm) {
  print_separator("MARK PHASE");
  printf("Marking all objects reachable from stack frames...\n\n");

  mark(vm);

  printf("Objects after marking:\n");
  print_vm_state(vm);
}

// Function to simulate trace phase with visualization
void simulate_trace_phase(vm_t *vm) {
  print_separator("TRACE PHASE");
  printf("Tracing through object references to mark transitively reachable "
         "objects...\n\n");

  trace(vm);

  printf("Objects after tracing:\n");
  print_vm_state(vm);
}

// Function to simulate sweep phase with visualization
void simulate_sweep_phase(vm_t *vm) {
  print_separator("SWEEP PHASE");
  printf("Sweeping unmarked objects and freeing memory...\n\n");

  size_t before_count = vm->objects->count;

  sweep(vm);

  size_t after_count = vm->objects->count;
  size_t freed_count = before_count - after_count;

  printf(RED "Freed %zu objects" RESET "\n", freed_count);
  printf("Objects remaining:\n");
  print_vm_state(vm);
}

// Function to wait for user input
void wait_for_user() {
  printf("\n" MAGENTA "Press Enter to continue..." RESET);
  getchar();
}

int main() {
  srand(time(NULL));

  printf(BOLD "🗑️  Mark-and-Sweep Garbage Collection Simulator" RESET "\n");
  printf("This demo shows how the garbage collector works step by step.\n");

  wait_for_user();

  // Initialize VM
  vm_t *vm = vm_new();

  print_separator("INITIALIZATION");
  printf("Created virtual machine with empty object pool and frame stack.\n");
  print_vm_state(vm);

  wait_for_user();

  // Create some frames and objects
  print_separator("CREATING OBJECTS AND FRAMES");

  frame_t *frame1 = vm_new_frame(vm);
  printf(BLUE "Created Frame 1" RESET "\n");

  // Create some objects and reference them
  printf("\nCreating objects:\n");
  snek_object_t *obj1 = create_random_object(vm);
  snek_object_t *obj2 = create_random_object(vm);
  snek_object_t *obj3 = create_random_object(vm);

  printf("\nReferencing objects in Frame 1:\n");
  frame_reference_object(frame1, obj1);
  frame_reference_object(frame1, obj2);
  printf("  " BLUE "Referenced 2 objects in Frame 1" RESET "\n");

  // Create another frame
  frame_t *frame2 = vm_new_frame(vm);
  printf("\n" BLUE "Created Frame 2" RESET "\n");

  // Create more objects
  printf("\nCreating more objects:\n");
  snek_object_t *obj4 = create_random_object(vm);
  snek_object_t *obj5 = create_random_object(vm);

  frame_reference_object(frame2, obj4);
  printf("  " BLUE "Referenced 1 object in Frame 2" RESET "\n");

  // obj3 and obj5 are not referenced by any frame (garbage)

  printf("\n" YELLOW "Current state:" RESET "\n");
  print_vm_state(vm);
  printf("\n");
  print_frame_references(vm);

  printf("\n" RED
         "Note: Some objects are not referenced by any frame (garbage)!" RESET
         "\n");

  wait_for_user();

  // Run garbage collection
  print_separator("GARBAGE COLLECTION CYCLE");
  printf("Starting mark-and-sweep garbage collection...\n");

  wait_for_user();

  // Mark phase
  simulate_mark_phase(vm);
  wait_for_user();

  // Trace phase
  simulate_trace_phase(vm);
  wait_for_user();

  // Sweep phase
  simulate_sweep_phase(vm);
  wait_for_user();

  // Pop a frame and run GC again
  print_separator("POPPING FRAME AND RUNNING GC AGAIN");
  printf("Removing Frame 2 to make more objects unreachable...\n\n");

  frame_free(vm_frame_pop(vm));
  printf(RED "Freed Frame 2" RESET "\n\n");

  print_frame_references(vm);

  printf("\nRunning garbage collection again...\n");
  wait_for_user();

  simulate_mark_phase(vm);
  wait_for_user();

  simulate_trace_phase(vm);
  wait_for_user();

  simulate_sweep_phase(vm);
  wait_for_user();

  // Final cleanup
  print_separator("CLEANUP");
  printf("Cleaning up remaining frames and VM...\n");

  while (vm->frames->count > 0) {
    frame_free(vm_frame_pop(vm));
  }

  printf("Running final garbage collection...\n");
  vm_collect_garbage(vm);

  printf("\nFinal VM state:\n");
  print_vm_state(vm);

  vm_free(vm);

  printf("\n" GREEN BOLD "✅ Garbage collection simulation complete!" RESET
         "\n");
  printf("All memory has been properly cleaned up.\n");

  return 0;
}
