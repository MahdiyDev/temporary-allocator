#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define MAX_ALLOCATIONS 100
#define BUFFER_SIZE 1024
#define INVALID_HANDLE (-1)

typedef struct {
    void* ptr;      // pointer into buffer (always buffer + offset)
    size_t size;
    size_t offset;  // offset in the buffer
    int is_used;
} Allocation;

typedef struct {
    char buffer[BUFFER_SIZE];
    Allocation allocations[MAX_ALLOCATIONS];
    size_t used; // total used bytes in buffer
} TempAllocator;

void temp_init(TempAllocator* a);
int temp_alloc(TempAllocator* a, size_t size);
void* temp_get_ptr(TempAllocator* a, int handle);
void temp_free(TempAllocator* a, int handle);
