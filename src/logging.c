#include "student_b_api.h"
#include <stdio.h>
#include <stdlib.h>

StatusCode progress_log_init(ProgressLog *log, size_t capacity) {
    if (!log) return STATUS_ERR_NULL_PTR;
    *log = (ProgressLog){0};
    if (!capacity) return STATUS_OK;
    if (capacity > SIZE_MAX / sizeof(*log->entries)) return STATUS_ERR_ALLOC;
    log->entries = malloc(capacity * sizeof(*log->entries));
    if (!log->entries) return STATUS_ERR_ALLOC;
    log->capacity = capacity;
    return STATUS_OK;
}

StatusCode progress_log_append(ProgressLog *log, const GenerationLog *entry) {
    if (!log || !entry) return STATUS_ERR_NULL_PTR;
    if (log->count > log->capacity || (log->capacity && !log->entries))
        return STATUS_ERR_INVALID_ARG;
    GenerationLog value = *entry;
    if (log->count == log->capacity) {
        if (log->capacity > SIZE_MAX / 2 / sizeof(*log->entries)) return STATUS_ERR_ALLOC;
        size_t capacity = log->capacity ? log->capacity * 2 : 16;
        GenerationLog *new_entries = realloc(log->entries, capacity * sizeof(*new_entries));
        if (!new_entries) return STATUS_ERR_ALLOC;
        log->entries = new_entries;
        log->capacity = capacity;
    }
    log->entries[log->count++] = value;
    return STATUS_OK;
}

StatusCode progress_log_export_csv(const ProgressLog *log, const char *filename) {
    if (!log || !filename) return STATUS_ERR_NULL_PTR;
    if (log->count > log->capacity || (log->count && !log->entries))
        return STATUS_ERR_INVALID_ARG;
    FILE *f = fopen(filename, "w");
    if (!f) return STATUS_ERR_IO;
    int ok = fprintf(f, "generation,best_conflicts,avg_conflicts,worst_conflicts,cumulative_evaluations\n") >= 0;
    for (size_t i = 0; ok && i < log->count; ++i) {
        const GenerationLog *e = &log->entries[i];
        ok = fprintf(f, "%d,%d,%.6f,%d,%lld\n",
                     e->generation, e->best_conflicts, e->avg_conflicts,
                     e->worst_conflicts, e->cumulative_evaluations) >= 0;
    }
    if (fclose(f) != 0) ok = 0;
    return ok ? STATUS_OK : STATUS_ERR_IO;
}

void progress_log_free(ProgressLog *log) {
    if (!log) return;
    free(log->entries);
    *log = (ProgressLog){0};
}
