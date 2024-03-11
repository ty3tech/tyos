// #include "t3/time.h"


// static const clock_t *__clock_instances;
// static const uint8_t __clock_count = 0;

// clock_t *clock_create() {
//     clock_t *self = talloc(sizeof(clock_t));

//     if (__clock_count == 0) {
//         __clock_instances = self;
//     } else {
//         __clock_instances = realloc(__clock_instances, sizeof(clock_t) * (__clock_count + 1));
//         __clock_instances[__clock_count] = &self;
//     }
//     __clock_instances++;

//     return self;
// }