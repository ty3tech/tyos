
#pragma once

#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/core/bin.h"


#if OS_CAPS(CORE_RAND)

float randf();
uint16_t rand8();
uint16_t rand16();
uint32_t rand32();
unsigned long rand64();
int rand_int32(int32_t min_inc, int32_t max_inc);
unsigned int rand_uint32(uint32_t min_inc, uint32_t max_inc);
long rand_int64(int64_t min_inc, int64_t max_inc);
unsigned long rand_uint64(uint64_t min_inc, uint64_t max_inc);
char rand_char(char min_inc, char max_inc);
byte_t rand_byte(byte_t min_inc, byte_t max_inc);
unsigned int rand_range(unsigned int min_inc, unsigned int max_exc);
bool rand_chance(float chance);
unsigned int rand_flag(unsigned int min, unsigned int max);
bytes_t *rand_bytes(len_t min, len_t max);
blob_t *rand_blob(len_t min_size, len_t max_size, char min_char, char max_char);
time_base_t rand_time(time_base_t min_inc, time_base_t max_inc);

#endif