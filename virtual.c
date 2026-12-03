#include "oslabs.h"

enum Policy { POLICY_FIFO, POLICY_LRU, POLICY_LFU };

static int is_better_victim(struct PTE cand, struct PTE best, enum Policy policy) {
    if (policy == POLICY_FIFO)
        return cand.arrival_timestamp < best.arrival_timestamp;
    if (policy == POLICY_LRU)
        return cand.last_access_timestamp < best.last_access_timestamp;
    return cand.reference_count < best.reference_count ||
           (cand.reference_count == best.reference_count &&
            cand.arrival_timestamp < best.arrival_timestamp);
}

static int select_victim(struct PTE page_table[TABLEMAX], int table_cnt, enum Policy policy) {
    int victim = -1;
    for (int i = 0; i < table_cnt; i++) {
        if (page_table[i].is_valid &&
            (victim == -1 || is_better_victim(page_table[i], page_table[victim], policy))) {
            victim = i;
        }
    }
    return victim;
}

static int process_page_access(struct PTE page_table[TABLEMAX], int *table_cnt,
                               int page_number, int frame_pool[POOLMAX],
                               int *frame_cnt, int current_timestamp,
                               enum Policy policy) {
    struct PTE *pte = &page_table[page_number];

    // Hit: page is already in memory
    if (pte->is_valid) {
        pte->last_access_timestamp = current_timestamp;
        pte->reference_count++;
        return pte->frame_number;
    }

    int frame;
    if (*frame_cnt > 0) {
        // Fault with a free frame available
        frame = frame_pool[0];
        for (int i = 0; i < *frame_cnt - 1; i++)
            frame_pool[i] = frame_pool[i + 1];
        (*frame_cnt)--;
    } else {
        // Fault with no free frames: evict a victim
        int victim = select_victim(page_table, *table_cnt, policy);
        if (victim == -1)
            return -1;

        frame = page_table[victim].frame_number;
        int reset = (policy == POLICY_LFU) ? 0 : -1;
        page_table[victim] = (struct PTE){0, -1, reset, reset, reset};
    }

    *pte = (struct PTE){1, frame, current_timestamp, current_timestamp, 1};
    return frame;
}

static int count_page_faults(struct PTE page_table[TABLEMAX], int table_cnt,
                             int reference_string[REFERENCEMAX], int reference_cnt,
                             int frame_pool[POOLMAX], int frame_cnt,
                             enum Policy policy) {
    int faults = 0;
    for (int i = 0; i < reference_cnt; i++) {
        int page = reference_string[i];
        if (!page_table[page].is_valid)
            faults++;
        process_page_access(page_table, &table_cnt, page, frame_pool, &frame_cnt, i + 1, policy);
    }
    return faults;
}

int process_page_access_fifo(struct PTE page_table[TABLEMAX], int *table_cnt,
                             int page_number, int frame_pool[POOLMAX],
                             int *frame_cnt, int current_timestamp) {
    return process_page_access(page_table, table_cnt, page_number, frame_pool, frame_cnt, current_timestamp, POLICY_FIFO);
}

int count_page_faults_fifo(struct PTE page_table[TABLEMAX], int table_cnt,
                           int reference_string[REFERENCEMAX], int reference_cnt,
                           int frame_pool[POOLMAX], int frame_cnt) {
    return count_page_faults(page_table, table_cnt, reference_string, reference_cnt, frame_pool, frame_cnt, POLICY_FIFO);
}

int process_page_access_lru(struct PTE page_table[TABLEMAX], int *table_cnt,
                            int page_number, int frame_pool[POOLMAX],
                            int *frame_cnt, int current_timestamp) {
    return process_page_access(page_table, table_cnt, page_number, frame_pool, frame_cnt, current_timestamp, POLICY_LRU);
}

int count_page_faults_lru(struct PTE page_table[TABLEMAX], int table_cnt,
                          int reference_string[REFERENCEMAX], int reference_cnt,
                          int frame_pool[POOLMAX], int frame_cnt) {
    return count_page_faults(page_table, table_cnt, reference_string, reference_cnt, frame_pool, frame_cnt, POLICY_LRU);
}

int process_page_access_lfu(struct PTE page_table[TABLEMAX], int *table_cnt,
                            int page_number, int frame_pool[POOLMAX],
                            int *frame_cnt, int current_timestamp) {
    return process_page_access(page_table, table_cnt, page_number, frame_pool, frame_cnt, current_timestamp, POLICY_LFU);
}

int count_page_faults_lfu(struct PTE page_table[TABLEMAX], int table_cnt,
                          int reference_string[REFERENCEMAX], int reference_cnt,
                          int frame_pool[POOLMAX], int frame_cnt) {
    return count_page_faults(page_table, table_cnt, reference_string, reference_cnt, frame_pool, frame_cnt, POLICY_LFU);
}