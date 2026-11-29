#include <stdlib.h>
#include "oslabs.h"

static struct RCB NULL_RCB = {0};

static int is_null(struct RCB r) {
    return !r.request_id && !r.arrival_timestamp && !r.cylinder && !r.address && !r.process_id;
}

static struct RCB arrive(struct RCB q[QUEUEMAX], int *cnt, struct RCB cur, struct RCB req) {
    if (is_null(cur)) return req;
    q[(*cnt)++] = req;
    return cur;
}

static struct RCB pop_at(struct RCB q[QUEUEMAX], int *cnt, int idx) {
    struct RCB out = q[idx];
    for (int i = idx; i < *cnt - 1; i++) q[i] = q[i + 1];
    (*cnt)--;
    return out;
}

struct RCB handle_request_arrival_fcfs(struct RCB q[QUEUEMAX], int *cnt, struct RCB cur, struct RCB req, int ts) {
    (void)ts;
    return arrive(q, cnt, cur, req);
}

struct RCB handle_request_completion_fcfs(struct RCB q[QUEUEMAX], int *cnt) {
    if (!*cnt) return NULL_RCB;
    int best = 0;
    for (int i = 1; i < *cnt; i++) {
        if (q[i].arrival_timestamp < q[best].arrival_timestamp) best = i;
    }
    return pop_at(q, cnt, best);
}

struct RCB handle_request_arrival_sstf(struct RCB q[QUEUEMAX], int *cnt, struct RCB cur, struct RCB req, int ts) {
    (void)ts;
    return arrive(q, cnt, cur, req);
}

struct RCB handle_request_completion_sstf(struct RCB q[QUEUEMAX], int *cnt, int cyl) {
    if (!*cnt) return NULL_RCB;
    int best = 0, best_d = abs(q[0].cylinder - cyl);
    for (int i = 1; i < *cnt; i++) {
        int d = abs(q[i].cylinder - cyl);
        if (d < best_d || (d == best_d && q[i].arrival_timestamp < q[best].arrival_timestamp)) {
            best = i;
            best_d = d;
        }
    }
    return pop_at(q, cnt, best);
}

struct RCB handle_request_arrival_look(struct RCB q[QUEUEMAX], int *cnt, struct RCB cur, struct RCB req, int ts) {
    (void)ts;
    return arrive(q, cnt, cur, req);
}

struct RCB handle_request_completion_look(struct RCB q[QUEUEMAX], int *cnt, int cyl, int dir) {
    if (!*cnt) return NULL_RCB;

    /* Pass: 0 = same cylinder, 1 = in scan direction, 2 = fallback any */
    for (int pass = 0; pass < 3; pass++) {
        int best = -1, best_d = 0;
        for (int i = 0; i < *cnt; i++) {
            int ok = (pass == 0) ? (q[i].cylinder == cyl)
                   : (pass == 1) ? (dir ? q[i].cylinder > cyl : q[i].cylinder < cyl)
                                 : 1;
            if (!ok) continue;
            int d = abs(q[i].cylinder - cyl);
            if (best == -1 || d < best_d ||
                (d == best_d && q[i].arrival_timestamp < q[best].arrival_timestamp)) {
                best = i;
                best_d = d;
            }
        }
        if (best != -1) return pop_at(q, cnt, best);
    }
    return NULL_RCB;
}
