#include "temporary_allocator.h"

void debug_dump_allocator(TempAllocator* a) {
    printf("--- Allocations (used=%zu) ---\n", a->used);
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (a->allocations[i].is_used) {
            printf("handle %2d: offset %3zu, size %3zu, ptr %p\n",
                i,
                a->allocations[i].offset,
                a->allocations[i].size,
                a->allocations[i].ptr);
        }
    }
    printf("------------------------------\n");
}

int main() {
    TempAllocator allocator;
    temp_init(&allocator);

    int handles_t[50];

    // allocate 50 ints
    for (int i = 0; i < 50; i++) {
        int h = temp_alloc(&allocator, sizeof(int));
        assert(h != INVALID_HANDLE && "ERROR: Out of metadata slots or memory");
        handles_t[i] = h;
        int* p = (int*)temp_get_ptr(&allocator, h);
        *p = i;
    }

    // allocate x, y, z using handles
    int h_x = temp_alloc(&allocator, sizeof(int));
    assert(h_x != INVALID_HANDLE);
    int* x = (int*)temp_get_ptr(&allocator, h_x);

    short h_y = (short)temp_alloc(&allocator, sizeof(short));
    assert(h_y != INVALID_HANDLE);
    short* y = (short*)temp_get_ptr(&allocator, h_y);

    int h_z = temp_alloc(&allocator, sizeof(char));
    assert(h_z != INVALID_HANDLE);
    char* z = (char*)temp_get_ptr(&allocator, h_z);

    *x = 123;
    *y = 343;
    *z = 'A';

    printf("Before freeing t[]:\n");
    debug_dump_allocator(&allocator);
    printf("x: %d, y: %d, z: %c\n", *x, *y, *z);

    // free t[]
    for (int i = 0; i < 50; i++) {
        temp_free(&allocator, handles_t[i]);
        // After frees you should re-resolve pointers if you want to use them:
        x = (int*)temp_get_ptr(&allocator, h_x);
        y = (short*)temp_get_ptr(&allocator, h_y);
        z = (char*)temp_get_ptr(&allocator, h_z);
    }

    // allocate 'a'
    int h_a = temp_alloc(&allocator, sizeof(int));
    assert(h_a != INVALID_HANDLE);
    int* a = (int*)temp_get_ptr(&allocator, h_a);
    *a = 123456;

    printf("\nAfter freeing t[] and allocating a:\n");
    debug_dump_allocator(&allocator);

    // re-resolve pointers before access
    x = (int*)temp_get_ptr(&allocator, h_x);
    y = (short*)temp_get_ptr(&allocator, h_y);
    z = (char*)temp_get_ptr(&allocator, h_z);
    a = (int*)temp_get_ptr(&allocator, h_a);

    printf("a: %d\n", *a);
    printf("x: %d, y: %d, z: %c\n", *x, *y, *z);

    size_t free_bytes = BUFFER_SIZE - allocator.used;
    printf("Used buffer bytes: %zu\n", allocator.used);
    printf("Free buffer bytes: %zu\n", free_bytes);

    return 0;
}