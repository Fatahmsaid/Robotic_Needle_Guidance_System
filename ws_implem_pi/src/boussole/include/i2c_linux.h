#pragma once
#include <cstdint>

/// déclarations des fonctions I2C pour Linux à la place de arduino Wire library ///

int i2c_open(const char *device, int addr);
int i2c_write_byte(int fd, uint8_t reg, uint8_t data);
int i2c_read_bytes(int fd, uint8_t reg, uint8_t *buf, int len);

