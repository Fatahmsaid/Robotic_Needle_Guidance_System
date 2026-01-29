#include "AK09918.h"
#include "i2c_linux.h"
#include <unistd.h>
#include <cstring>

static int fd_mag = -1;

AK09918::AK09918() {
    _addr = AK09918_I2C_ADDR;
}

AK09918_err_type_t AK09918::initialize(AK09918_mode_type_t mode) {
    fd_mag = i2c_open("/dev/i2c-1", _addr);
    if (fd_mag < 0) return AK09918_ERR_READ_FAILED;

    _mode = mode;
    return switchMode(mode);
}

AK09918_err_type_t AK09918::isDataReady() {
    uint8_t st1;
    if (i2c_read_bytes(fd_mag, AK09918_ST1, &st1, 1) != 1)
        return AK09918_ERR_READ_FAILED;

    return (st1 & AK09918_DRDY_BIT) ? AK09918_ERR_OK : AK09918_ERR_NOT_RDY;
}

AK09918_err_type_t AK09918::getRawData(int32_t* x, int32_t* y, int32_t* z) {
    uint8_t buf[8];
    if (i2c_read_bytes(fd_mag, AK09918_HXL, buf, 8) != 8)
        return AK09918_ERR_READ_FAILED;

    *x = (int16_t)(buf[1] << 8 | buf[0]);
    *y = (int16_t)(buf[3] << 8 | buf[2]);
    *z = (int16_t)(buf[5] << 8 | buf[4]);

    if (buf[7] & AK09918_HOFL_BIT)
        return AK09918_ERR_OVERFLOW;

    return AK09918_ERR_OK;
}

AK09918_err_type_t AK09918::getData(int32_t* x, int32_t* y, int32_t* z) {
    AK09918_err_type_t err = getRawData(x, y, z);
    *x = *x * 15 / 100;
    *y = *y * 15 / 100;
    *z = *z * 15 / 100;
    return err;
}

AK09918_err_type_t AK09918::switchMode(AK09918_mode_type_t mode) {
    uint8_t m = mode;
    if (i2c_write_byte(fd_mag, AK09918_CNTL2, m) != 2)
        return AK09918_ERR_WRITE_FAILED;
    _mode = mode;
    usleep(1000);
    return AK09918_ERR_OK;
}

AK09918_err_type_t AK09918::reset() {
    if (i2c_write_byte(fd_mag, AK09918_CNTL3, AK09918_SRST_BIT) != 2)
        return AK09918_ERR_WRITE_FAILED;
    return AK09918_ERR_OK;
}

uint16_t AK09918::getDeviceID() {
    uint8_t buf[2];
    i2c_read_bytes(fd_mag, AK09918_WIA1, buf, 2);
    return (buf[0] << 8) | buf[1];
}


const char* AK09918::strError(AK09918_err_type_t err) {
    switch (err) {
        case AK09918_ERR_OK: return "OK";
        case AK09918_ERR_DOR: return "Data skipped";
        case AK09918_ERR_NOT_RDY: return "Not ready";
        case AK09918_ERR_TIMEOUT: return "Timeout";
        case AK09918_ERR_SELFTEST_FAILED: return "Self test failed";
        case AK09918_ERR_OVERFLOW: return "Sensor overflow";
        case AK09918_ERR_WRITE_FAILED: return "Write failed";
        case AK09918_ERR_READ_FAILED: return "Read failed";
        default: return "Unknown error";
    }
}


