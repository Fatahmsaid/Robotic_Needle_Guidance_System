// compass.cpp — Linux version pour I2C
// Compile avec : g++ compass.cpp -o compass -lwiringPi

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "AK09918.h"
#include "ICM20600.h"
#include <chrono>
#include <thread>

unsigned long millis() {
    static auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
}


void delay(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}


// (les fichiers AK09918.h / ICM20600.h sont repris de la lib Seeed)

static double declination_degrees = 2.86;  // ajuster selon ta localisation

// calibration
void calibrate(AK09918 &mag, int32_t &offx, int32_t &offy, int32_t &offz, unsigned long timeout_ms) {
    int32_t x, y, z;
    mag.getData(&x, &y, &z);

    int32_t xmin = x, xmax = x;
    int32_t ymin = y, ymax = y;
    int32_t zmin = z, zmax = z;

    unsigned long start = millis();
    while ((millis() - start) < timeout_ms) {
        mag.getData(&x, &y, &z);
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;
        if (z < zmin) zmin = z;
        if (z > zmax) zmax = z;
        delay(50);
    }
    offx = xmin + (xmax - xmin)/2;
    offy = ymin + (ymax - ymin)/2;
    offz = zmin + (zmax - zmin)/2;
}

int main() {



    AK09918 mag;
    ICM20600 imu(true);

    // initialiser capteurs
    mag.initialize();
    imu.initialize();

    // basculer AK09918 en mode continu 100Hz
    mag.switchMode(AK09918_POWER_DOWN);
    mag.switchMode(AK09918_CONTINUOUS_100HZ);

    printf("Waiting for data ready...\n");
    while (mag.isDataReady() != AK09918_ERR_OK) {
        delay(100);
        printf(".");
    }
    printf("\nCalibration: faire une figure 8 pendant 10 s...\n");

    int32_t offx=0, offy=0, offz=0;
    calibrate(mag, offx, offy, offz, 10000);

    while (true) {
        int16_t ax, ay, az;
        int32_t mx, my, mz;

        imu.getAcceleration(&ax, &ay, &az);
        mag.getData(&mx, &my, &mz);

        // offset
        mx -= offx;
        my -= offy;
        mz -= offz;

        // roll & pitch
        double roll  = atan2((double)ay, (double)az);
        double pitch = atan2(-(double)ax,
                             sqrt((double)ay*ay + (double)az*az));

        // heading tilt‐compensated
        double Xh = mx * cos(pitch) + my * sin(roll)*sin(pitch) + mz * cos(roll)*sin(pitch);
        double Yh = my * cos(roll) - mz * sin(roll);

        double heading = atan2(Yh, Xh) * 180.0 / M_PI + 180.0 + declination_degrees;

        if (heading > 360.0) heading -= 360.0;
        if (heading < 0.0)   heading += 360.0;

        printf("Roll: %.2fº  Pitch: %.2fº  Heading: %.2fº\n",
               roll*180.0/M_PI, pitch*180.0/M_PI, heading);

        delay(500);
    }

    return 0;
}



// g++ compass.cpp AK09918.cpp ICM20600.cpp i2c_linux.cpp -o compass -li2c -lm -std=c++17


