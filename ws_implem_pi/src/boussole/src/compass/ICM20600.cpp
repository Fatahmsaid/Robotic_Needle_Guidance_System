#include "ICM20600.h"
#include "i2c_linux.h"
#include <unistd.h>

static int fd_imu = -1;

ICM20600::ICM20600(bool AD0) {
    _addr = AD0 ? ICM20600_I2C_ADDR2 : ICM20600_I2C_ADDR1;
}

uint8_t ICM20600::getDeviceID() {
    uint8_t id;
    i2c_read_bytes(fd_imu, ICM20600_WHO_AM_I, &id, 1);
    return id;
}

void ICM20600::initialize() {
    fd_imu = i2c_open("/dev/i2c-1", _addr);
    if (fd_imu < 0) return;

    i2c_write_byte(fd_imu, ICM20600_CONFIG, 0x00);
    i2c_write_byte(fd_imu, ICM20600_FIFO_EN, 0x00);

    setPowerMode(ICM_6AXIS_LOW_POWER);
    setGyroScaleRange(RANGE_2K_DPS);
    setGyroOutputDataRate(GYRO_RATE_1K_BW_176);
    setGyroAverageSample(GYRO_AVERAGE_1);

    setAccScaleRange(RANGE_16G);
    setAccOutputDataRate(ACC_RATE_1K_BW_420);
    setAccAverageSample(ACC_AVERAGE_4);
}

void ICM20600::setPowerMode(icm20600_power_type_t mode) {
    uint8_t pwr1, pwr2 = 0x00, gyro_lp;

    i2c_read_bytes(fd_imu, ICM20600_PWR_MGMT_1, &pwr1, 1);
    i2c_read_bytes(fd_imu, ICM20600_GYRO_LP_MODE_CFG, &gyro_lp, 1);

    pwr1 &= 0x8f;
    gyro_lp &= 0x7f;

    if (mode == ICM_SLEEP_MODE) pwr1 |= 0x40;
    if (mode == ICM_6AXIS_LOW_POWER) gyro_lp |= 0x80;

    i2c_write_byte(fd_imu, ICM20600_PWR_MGMT_1, pwr1);
    i2c_write_byte(fd_imu, ICM20600_PWR_MGMT_2, pwr2);
    i2c_write_byte(fd_imu, ICM20600_GYRO_LP_MODE_CFG, gyro_lp);
}

void ICM20600::setAccScaleRange(acc_scale_type_t range) {
    uint8_t data;
    i2c_read_bytes(fd_imu, ICM20600_ACCEL_CONFIG, &data, 1);
    data &= 0xe7;

    switch (range) {
        case RANGE_2G:  _acc_scale = 4000; break;
        case RANGE_4G:  _acc_scale = 8000; data |= 0x08; break;
        case RANGE_8G:  _acc_scale = 16000; data |= 0x10; break;
        case RANGE_16G: _acc_scale = 32000; data |= 0x18; break;
    }
    i2c_write_byte(fd_imu, ICM20600_ACCEL_CONFIG, data);
}

void ICM20600::setGyroScaleRange(gyro_scale_type_t range) {
    uint8_t data;
    i2c_read_bytes(fd_imu, ICM20600_GYRO_CONFIG, &data, 1);
    data &= 0xe7;

    switch (range) {
        case RANGE_250_DPS: _gyro_scale = 500; break;
        case RANGE_500_DPS: _gyro_scale = 1000; data |= 0x08; break;
        case RANGE_1K_DPS:  _gyro_scale = 2000; data |= 0x10; break;
        case RANGE_2K_DPS:  _gyro_scale = 4000; data |= 0x18; break;
    }
    i2c_write_byte(fd_imu, ICM20600_GYRO_CONFIG, data);
}

void ICM20600::getAcceleration(int16_t* x, int16_t* y, int16_t* z) {
    uint8_t buf[6];
    i2c_read_bytes(fd_imu, ICM20600_ACCEL_XOUT_H, buf, 6);

    *x = (int16_t)(buf[0] << 8 | buf[1]);
    *y = (int16_t)(buf[2] << 8 | buf[3]);
    *z = (int16_t)(buf[4] << 8 | buf[5]);
}

void ICM20600::getGyroscope(int16_t* x, int16_t* y, int16_t* z) {
    uint8_t buf[6];
    i2c_read_bytes(fd_imu, ICM20600_GYRO_XOUT_H, buf, 6);

    *x = (int16_t)(buf[0] << 8 | buf[1]);
    *y = (int16_t)(buf[2] << 8 | buf[3]);
    *z = (int16_t)(buf[4] << 8 | buf[5]);
}

int16_t ICM20600::getTemperature() {
    uint8_t buf[2];
    i2c_read_bytes(fd_imu, ICM20600_TEMP_OUT_H, buf, 2);
    int16_t raw = (buf[0] << 8) | buf[1];
    return raw / 327 + 25;
}

void ICM20600::reset() {
    uint8_t data;
    i2c_read_bytes(fd_imu, ICM20600_USER_CTRL, &data, 1);
    data |= ICM20600_RESET_BIT;
    i2c_write_byte(fd_imu, ICM20600_USER_CTRL, data);
}


// ===== Missing functions for Linux build =====

void ICM20600::setGyroOutputDataRate(gyro_lownoise_odr_type_t) {
    // Not implemented on Linux port
}

void ICM20600::setGyroAverageSample(gyro_averaging_sample_type_t) {
    // Not implemented on Linux port
}

void ICM20600::setAccOutputDataRate(acc_lownoise_odr_type_t) {
    // Not implemented on Linux port
}

void ICM20600::setAccAverageSample(acc_averaging_sample_type_t) {
    // Not implemented on Linux port
}

