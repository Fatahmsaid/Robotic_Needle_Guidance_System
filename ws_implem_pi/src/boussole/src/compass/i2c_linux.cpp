#include "i2c_linux.h"
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>


/// fonction d'ouverture I2C pour Linux ///
int i2c_open(const char *device, int addr) {
    int fd = open(device, O_RDWR);
    if (fd < 0) return -1;
    if (ioctl(fd, I2C_SLAVE, addr) < 0) return -1;
    return fd;
}

/// fonction d'écriture I2C pour Linux ///
int i2c_write_byte(int fd, uint8_t reg, uint8_t data) {
    uint8_t buf[2] = {reg, data};
    return write(fd, buf, 2);
}


/// fonction de lecture I2C pour Linux ///
int i2c_read_bytes(int fd, uint8_t reg, uint8_t *buf, int len) {
    write(fd, &reg, 1);
    return read(fd, buf, len);
}

