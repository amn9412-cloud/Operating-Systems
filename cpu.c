#include "oslabs.h"

static struct PCB NULL_PCB = {0};

static int min2(int a, int b) { return a < b ? a : b; }

static void push(struct PCB q[QUEUEMAX], int *cnt, struct PCB p) { q[(*cnt)++] = p; }

static struct PCB pop(struct PCB q[QUEUEMAX], int *cnt, int idx) {
    struct PCB out = q[idx];
    for (int i = idx; i < *cnt - 1; i++) q[i] = q[i + 1];
    (*cnt)--;
    return out;
}

static struct PCB start_now(struct PCB p, int t, int end_at) {
    p.execution_starttime = t;
    p.execution_endtime = end_at;
    p.remaining_bursttime = p.total_bursttime;
    return p;
}

static struct PCB wait_queued(struct PCB p) {
    p.execution_starttime = 0;
    p.execution_endtime = 0;
    p.remaining_bursttime = p.total_bursttime;
    return p;
}

/* ==================== PP ==================== */

struct PCB handle_process_arrival_pp(struct PCB q[QUEUEMAX], int *cnt,
                                     struct PCB cur, struct PCB nw, int t) {
    if (!cur.process_id) return start_now(nw, t, t + nw.total_bursttime);
    if (nw.process_priority < cur.process_priority) {
        cur.remaining_bursttime -= (t - cur.execution_starttime);
        cur.execution_endtime = 0;
        push(q, cnt, cur);
        return start_now(nw, t, t + nw.total_bursttime);
    }
    push(q, cnt, wait_queued(nw));
    return cur;
}

struct PCB handle_process_completion_pp(struct PCB q[QUEUEMAX], int *cnt, int t) {
    if (!*cnt) return NULL_PCB;
    int best = 0;
    for (int i = 1; i < *cnt; i++) {
        if (q[i].process_priority < q[best].process_priority ||
            (q[i].process_priority == q[best].process_priority &&
             q[i].arrival_timestamp < q[best].arrival_timestamp))
            best = i;
    }
    struct PCB next = pop(q, cnt, best);
    next.execution_starttime = t;
    next.execution_endtime = t + next.remaining_bursttime;
    return next;
}

/* ==================== SRTP ==================== */

struct PCB handle_process_arrival_srtp(struct PCB q[QUEUEMAX], int *cnt,
                                       struct PCB cur, struct PCB nw, int t) {
    if (!cur.process_id) return start_now(nw, t, t + nw.total_bursttime);
    if (nw.total_bursttime < cur.remaining_bursttime) {
        cur.remaining_bursttime -= (t - cur.execution_starttime);
        cur.execution_starttime = 0;
        cur.execution_endtime = 0;
        push(q, cnt, cur);
        return start_now(nw, t, t + nw.total_bursttime);
    }
    push(q, cnt, wait_queued(nw));
    return cur;
}

struct PCB handle_process_completion_srtp(struct PCB q[QUEUEMAX], int *cnt, int t) {
    if (!*cnt) return NULL_PCB;
    int best = 0;
    for (int i = 1; i < *cnt; i++) {
        if (q[i].remaining_bursttime < q[best].remaining_bursttime ||
            (q[i].remaining_bursttime == q[best].remaining_bursttime &&
             q[i].arrival_timestamp < q[best].arrival_timestamp))
            best = i;
    }
    struct PCB next = pop(q, cnt, best);
    next.execution_starttime = t;
    next.execution_endtime = t + next.remaining_bursttime;
    return next;
}

/* ==================== RR ==================== */

struct PCB handle_process_arrival_rr(struct PCB q[QUEUEMAX], int *cnt,
                                     struct PCB cur, struct PCB nw, int t, int qnt) {
    if (!cur.process_id) return start_now(nw, t, t + min2(qnt, nw.total_bursttime));
    push(q, cnt, wait_queued(nw));
    return cur;
}

struct PCB handle_process_completion_rr(struct PCB q[QUEUEMAX], int *cnt, int t, int qnt) {
    if (!*cnt) return NULL_PCB;
    int best = 0;
    for (int i = 1; i < *cnt; i++) {
        if (q[i].arrival_timestamp < q[best].arrival_timestamp) best = i;
    }
    struct PCB next = pop(q, cnt, best);
    next.execution_starttime = t;
    next.execution_endtime = t + min2(qnt, next.remaining_bursttime);
    return next;
}