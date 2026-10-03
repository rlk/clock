# Clock Firmware

# Frame buffer format

struct display {
    unsigned int d0 : 1;
    unsigned int p0 : 7;
    unsigned int d1 : 1;
    unsigned int p1 : 7;
    unsigned int in : 4;
};
