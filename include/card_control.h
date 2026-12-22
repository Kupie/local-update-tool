#pragma once
#include <switch.h>

/* Read the NACP directly from the currently inserted card's Control FS.
   This is a read-only fallback for key cards whose NS control lookup fails. */
Result labReadInsertedCardControl(u64 application_id, void *buffer,
    size_t capacity, size_t *actual_size);
