#pragma once
#include <cstdint>

int i2c_open(const char *device, int addr);
int i2c_write_byte(int fd, uint8_t reg, uint8_t data);
int i2c_read_bytes(int fd, uint8_t reg, uint8_t *buf, int len);

