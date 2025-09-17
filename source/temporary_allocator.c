#include "temporary_allocator.h"

void temp_init(TempAllocator* a) {
    a->used = 0;
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        a->allocations[i].ptr = NULL;
        a->allocations[i].size = 0;
        a->allocations[i].offset = 0;
        a->allocations[i].is_used = 0;
    }
}

// allocate and return a handle (index) or INVALID_HANDLE on failure
int temp_alloc(TempAllocator* a, size_t size) {
    if (size == 0) return INVALID_HANDLE;
    if (a->used + size > BUFFER_SIZE) return INVALID_HANDLE;

    // find first free slot in allocations[]
    int slot = INVALID_HANDLE;
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (!a->allocations[i].is_used) {
            slot = i;
            break;
        }
    }
    if (slot == INVALID_HANDLE) return INVALID_HANDLE; // no metadata slot available

    a->allocations[slot].offset = a->used;
    a->allocations[slot].size = size;
    a->allocations[slot].ptr = a->buffer + a->used;
    a->allocations[slot].is_used = 1;

    a->used += size;
    return slot;
}

// return the current pointer for a handle, or NULL if invalid
void* temp_get_ptr(TempAllocator* a, int handle) {
    if (handle < 0 || handle >= MAX_ALLOCATIONS) return NULL;
    if (!a->allocations[handle].is_used) return NULL;
    return a->allocations[handle].ptr;
}

// free by handle. compacts memory and updates ptr/offset for later allocations.
// handles remain valid for surviving allocations.
void temp_free(TempAllocator* a, int handle) {
    if (handle < 0 || handle >= MAX_ALLOCATIONS) return;
    if (!a->allocations[handle].is_used) return;

    size_t freed_offset = a->allocations[handle].offset;
    size_t freed_size = a->allocations[handle].size;

    // If the freed block is the last used block in the buffer (highest offset),
    // we can just reduce 'used' and mark slot unused without memmove.
    size_t highest_offset = 0;
    int has_higher = 0;
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (a->allocations[i].is_used) {
            if (!has_higher || a->allocations[i].offset > highest_offset) {
                highest_offset = a->allocations[i].offset;
                has_higher = 1;
            }
        }
    }

    if (has_higher && highest_offset == freed_offset) {
        // freed block was at the end
        a->allocations[handle].is_used = 0;
        a->allocations[handle].ptr = NULL;
        a->allocations[handle].size = 0;
        a->allocations[handle].offset = 0;
        a->used -= freed_size;
        return;
    }

    // Otherwise compact: move later allocations forward and update their offsets/ptrs
    for (int i = 0; i < MAX_ALLOCATIONS; i++) {
        if (a->allocations[i].is_used && a->allocations[i].offset > freed_offset) {
            // move block forward by freed_size
            memmove(
                a->buffer + a->allocations[i].offset - freed_size,
                a->buffer + a->allocations[i].offset,
                a->allocations[i].size
            );
            a->allocations[i].offset -= freed_size;
            a->allocations[i].ptr = a->buffer + a->allocations[i].offset;
        }
    }

    // mark freed metadata slot as unused (do not shift metadata array)
    a->allocations[handle].is_used = 0;
    a->allocations[handle].ptr = NULL;
    a->allocations[handle].size = 0;
    a->allocations[handle].offset = 0;

    a->used -= freed_size;
}
