#include <limits.h>
#include "oslabs.h"

static int pop_free_frame(int frame_pool[POOLMAX], int *frame_cnt) {
    int frame = frame_pool[0];
    for (int i = 0; i < *frame_cnt - 1; i++) {
        frame_pool[i] = frame_pool[i + 1];
    }
    (*frame_cnt)--;
    return frame;
}

int process_page_access_fifo(struct PTE page_table[TABLEMAX], int *table_cnt,
                             int page_number, int frame_pool[POOLMAX],
                             int *frame_cnt, int current_timestamp) {
    // Case 1: Page is already in memory (hit)
    if (page_table[page_number].is_valid) {
        page_table[page_number].last_access_timestamp = current_timestamp;
        page_table[page_number].reference_count++;
        return page_table[page_number].frame_number;
    }

    // Case 2: Page fault with free frames available
    if (*frame_cnt > 0) {
        int frame = pop_free_frame(frame_pool, frame_cnt);
        page_table[page_number].is_valid = 1;
        page_table[page_number].frame_number = frame;
        page_table[page_number].arrival_timestamp = current_timestamp;
        page_table[page_number].last_access_timestamp = current_timestamp;
        page_table[page_number].reference_count = 1;
        return frame;
    }

    // Case 3: Page fault with no free frames (evict smallest arrival_timestamp)
    int victim = -1;
    int min_arrival = INT_MAX;
    for (int i = 0; i < *table_cnt; i++) {
        if (page_table[i].is_valid && page_table[i].arrival_timestamp < min_arrival) {
            min_arrival = page_table[i].arrival_timestamp;
            victim = i;
        }
    }

    if (victim == -1) {
        return -1;
    }

    int freed_frame = page_table[victim].frame_number;
    page_table[victim].is_valid = 0;
    page_table[victim].frame_number = -1;
    page_table[victim].arrival_timestamp = -1;
    page_table[victim].last_access_timestamp = -1;
    page_table[victim].reference_count = -1;

    page_table[page_number].is_valid = 1;
    page_table[page_number].frame_number = freed_frame;
    page_table[page_number].arrival_timestamp = current_timestamp;
    page_table[page_number].last_access_timestamp = current_timestamp;
    page_table[page_number].reference_count = 1;

    return freed_frame;
}

int count_page_faults_fifo(struct PTE page_table[TABLEMAX], int table_cnt,
                           int reference_string[REFERENCEMAX], int reference_cnt,
                           int frame_pool[POOLMAX], int frame_cnt) {
    int faults = 0;
    int timestamp = 1;

    for (int i = 0; i < reference_cnt; i++) {
        int page = reference_string[i];
        if (!page_table[page].is_valid) {
            faults++;
        }
        process_page_access_fifo(page_table, &table_cnt, page, frame_pool, &frame_cnt, timestamp);
        timestamp++;
    }

    return faults;
}

int process_page_access_lru(struct PTE page_table[TABLEMAX], int *table_cnt,
                            int page_number, int frame_pool[POOLMAX],
                            int *frame_cnt, int current_timestamp) {
    // Case 1: Page is already in memory (hit)
    if (page_table[page_number].is_valid) {
        page_table[page_number].last_access_timestamp = current_timestamp;
        page_table[page_number].reference_count++;
        return page_table[page_number].frame_number;
    }

    // Case 2: Page fault with free frames available
    if (*frame_cnt > 0) {
        int frame = pop_free_frame(frame_pool, frame_cnt);
        page_table[page_number].is_valid = 1;
        page_table[page_number].frame_number = frame;
        page_table[page_number].arrival_timestamp = current_timestamp;
        page_table[page_number].last_access_timestamp = current_timestamp;
        page_table[page_number].reference_count = 1;
        return frame;
    }

    // Case 3: Page fault with no free frames (evict smallest last_access_timestamp)
    int victim = -1;
    int min_last_access = INT_MAX;
    for (int i = 0; i < *table_cnt; i++) {
        if (page_table[i].is_valid && page_table[i].last_access_timestamp < min_last_access) {
            min_last_access = page_table[i].last_access_timestamp;
            victim = i;
        }
    }

    if (victim == -1) {
        return -1;
    }

    int freed_frame = page_table[victim].frame_number;
    page_table[victim].is_valid = 0;
    page_table[victim].frame_number = -1;
    page_table[victim].arrival_timestamp = -1;
    page_table[victim].last_access_timestamp = -1;
    page_table[victim].reference_count = -1;

    page_table[page_number].is_valid = 1;
    page_table[page_number].frame_number = freed_frame;
    page_table[page_number].arrival_timestamp = current_timestamp;
    page_table[page_number].last_access_timestamp = current_timestamp;
    page_table[page_number].reference_count = 1;

    return freed_frame;
}

int count_page_faults_lru(struct PTE page_table[TABLEMAX], int table_cnt,
                          int reference_string[REFERENCEMAX], int reference_cnt,
                          int frame_pool[POOLMAX], int frame_cnt) {
    int faults = 0;
    int timestamp = 1;

    for (int i = 0; i < reference_cnt; i++) {
        int page = reference_string[i];
        if (!page_table[page].is_valid) {
            faults++;
        }
        process_page_access_lru(page_table, &table_cnt, page, frame_pool, &frame_cnt, timestamp);
        timestamp++;
    }

    return faults;
}

int process_page_access_lfu(struct PTE page_table[TABLEMAX], int *table_cnt,
                            int page_number, int frame_pool[POOLMAX],
                            int *frame_cnt, int current_timestamp) {
    // Case 1: Page is already in memory (hit)
    if (page_table[page_number].is_valid) {
        page_table[page_number].last_access_timestamp = current_timestamp;
        page_table[page_number].reference_count++;
        return page_table[page_number].frame_number;
    }

    // Case 2: Page fault with free frames available
    if (*frame_cnt > 0) {
        int frame = pop_free_frame(frame_pool, frame_cnt);
        page_table[page_number].is_valid = 1;
        page_table[page_number].frame_number = frame;
        page_table[page_number].arrival_timestamp = current_timestamp;
        page_table[page_number].last_access_timestamp = current_timestamp;
        page_table[page_number].reference_count = 1;
        return frame;
    }

    // Case 3: Page fault with no free frames (evict smallest reference_count; break ties by smallest arrival_timestamp)
    int victim = -1;
    int min_ref_count = INT_MAX;
    int min_arrival = INT_MAX;
    for (int i = 0; i < *table_cnt; i++) {
        if (page_table[i].is_valid) {
            if (page_table[i].reference_count < min_ref_count ||
                (page_table[i].reference_count == min_ref_count &&
                 page_table[i].arrival_timestamp < min_arrival)) {
                min_ref_count = page_table[i].reference_count;
                min_arrival = page_table[i].arrival_timestamp;
                victim = i;
            }
        }
    }

    if (victim == -1) {
        return -1;
    }

    int freed_frame = page_table[victim].frame_number;
    page_table[victim].is_valid = 0;
    page_table[victim].frame_number = -1;
    page_table[victim].arrival_timestamp = 0;
    page_table[victim].last_access_timestamp = 0;
    page_table[victim].reference_count = 0;

    page_table[page_number].is_valid = 1;
    page_table[page_number].frame_number = freed_frame;
    page_table[page_number].arrival_timestamp = current_timestamp;
    page_table[page_number].last_access_timestamp = current_timestamp;
    page_table[page_number].reference_count = 1;

    return freed_frame;
}

int count_page_faults_lfu(struct PTE page_table[TABLEMAX], int table_cnt,
                          int reference_string[REFERENCEMAX], int reference_cnt,
                          int frame_pool[POOLMAX], int frame_cnt) {
    int faults = 0;
    int timestamp = 1;

    for (int i = 0; i < reference_cnt; i++) {
        int page = reference_string[i];
        if (!page_table[page].is_valid) {
            faults++;
        }
        process_page_access_lfu(page_table, &table_cnt, page, frame_pool, &frame_cnt, timestamp);
        timestamp++;
    }

    return faults;
}
