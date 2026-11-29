#include "oslabs.h"

static struct MEMORY_BLOCK NULL_BLOCK = {0};

static void drop(struct MEMORY_BLOCK m[MAPMAX], int *cnt, int idx) {
    for (int i = idx; i < *cnt - 1; i++) m[i] = m[i + 1];
    (*cnt)--;
}

static struct MEMORY_BLOCK alloc_idx(struct MEMORY_BLOCK m[MAPMAX], int *cnt,
                                     int idx, int req, int pid) {
    if (m[idx].segment_size == req) {
        m[idx].process_id = pid;
        return m[idx];
    }

    int start = m[idx].start_address, end = m[idx].end_address, sz = m[idx].segment_size;
    for (int i = *cnt - 1; i > idx; i--) m[i + 1] = m[i];
    (*cnt)++;

    m[idx] = (struct MEMORY_BLOCK){start, start + req - 1, req, pid};
    m[idx + 1] = (struct MEMORY_BLOCK){start + req, end, sz - req, 0};
    return m[idx];
}

struct MEMORY_BLOCK best_fit_allocate(int req, struct MEMORY_BLOCK m[MAPMAX], int *cnt, int pid) {
    int best = -1;
    for (int i = 0; i < *cnt; i++) {
        if (!m[i].process_id && m[i].segment_size >= req &&
            (best == -1 || m[i].segment_size < m[best].segment_size))
            best = i;
    }
    return best == -1 ? NULL_BLOCK : alloc_idx(m, cnt, best, req, pid);
}

struct MEMORY_BLOCK first_fit_allocate(int req, struct MEMORY_BLOCK m[MAPMAX], int *cnt, int pid) {
    for (int i = 0; i < *cnt; i++) {
        if (!m[i].process_id && m[i].segment_size >= req)
            return alloc_idx(m, cnt, i, req, pid);
    }
    return NULL_BLOCK;
}

struct MEMORY_BLOCK worst_fit_allocate(int req, struct MEMORY_BLOCK m[MAPMAX], int *cnt, int pid) {
    int best = -1;
    for (int i = 0; i < *cnt; i++) {
        if (!m[i].process_id && m[i].segment_size >= req &&
            (best == -1 || m[i].segment_size > m[best].segment_size))
            best = i;
    }
    return best == -1 ? NULL_BLOCK : alloc_idx(m, cnt, best, req, pid);
}

struct MEMORY_BLOCK next_fit_allocate(int req, struct MEMORY_BLOCK m[MAPMAX], int *cnt,
                                      int pid, int last_addr) {
    for (int i = 0; i < *cnt; i++) {
        if (!m[i].process_id && m[i].start_address >= last_addr && m[i].segment_size >= req)
            return alloc_idx(m, cnt, i, req, pid);
    }
    return NULL_BLOCK;
}

void release_memory(struct MEMORY_BLOCK freed, struct MEMORY_BLOCK m[MAPMAX], int *cnt) {
    int idx = -1;
    for (int i = 0; i < *cnt; i++) {
        if (m[i].start_address == freed.start_address && m[i].end_address == freed.end_address) {
            m[i].process_id = 0;
            idx = i;
            break;
        }
    }
    if (idx == -1) return;

    if (idx + 1 < *cnt && !m[idx + 1].process_id) {
        m[idx].end_address = m[idx + 1].end_address;
        m[idx].segment_size += m[idx + 1].segment_size;
        drop(m, cnt, idx + 1);
    }
    if (idx > 0 && !m[idx - 1].process_id) {
        m[idx - 1].end_address = m[idx].end_address;
        m[idx - 1].segment_size += m[idx].segment_size;
        drop(m, cnt, idx);
    }
}