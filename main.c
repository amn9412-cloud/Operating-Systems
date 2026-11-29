#ifndef OSLABS_H
#define OSLABS_H

#define QUEUEMAX 50

struct RCB {
    int request_id;
    int arrival_timestamp;
    int cylinder;
    int address;
    int process_id;
};

#endif
