#ifndef __SID_H_
#define __SID_H_

// GPIOs. The PIO writes D0-D7 and A0-A4 together, so they must be in this order:
//   BASE_PIN + 0 to 7   D0 to D7  (GP2 to GP9)
//   BASE_PIN + 8 to 12  A0 to A4  (GP10 to GP14)
#define BASE_PIN 2
#define CS 	15
#define CLK 16
#define RES 17

#define QUEUE_SIZE 1024

#endif
