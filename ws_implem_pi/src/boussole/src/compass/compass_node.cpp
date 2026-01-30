#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <deque>

#include "AK09918.h"
#include "ICM20600.h"

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

///// Noued qui publie la valeur du nord magnétique lissé en degrés dans /valeur_nord ///

using namespace std::chrono_literals;

static double declination_degrees = 2.86; // Pour Paris

unsigned long millis() {
    static auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
}

void delay(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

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

class CompassNode : public rclcpp::Node {
public:
    CompassNode() : Node("compass_node") {

        publisher_ = this->create_publisher<std_msgs::msg::Float32>("/valeur_nord", 10);

        RCLCPP_INFO(this->get_logger(), "Initialisation IMU...");

        mag.initialize();
        imu.initialize();

        mag.switchMode(AK09918_POWER_DOWN);
        mag.switchMode(AK09918_CONTINUOUS_100HZ);

        while (mag.isDataReady() != AK09918_ERR_OK) {
            delay(100);
        }

        RCLCPP_INFO(this->get_logger(), "Calibration: faire une figure 8...");
        calibrate(mag, offx, offy, offz, 10000);

        timer_ = this->create_wall_timer(
            500ms, std::bind(&CompassNode::loop, this));
    }

private:
    void loop() {
        int16_t ax, ay, az;
        int32_t mx, my, mz;

        imu.getAcceleration(&ax, &ay, &az);
        mag.getData(&mx, &my, &mz);

        mx -= offx;
        my -= offy;
        mz -= offz;

        double roll  = atan2((double)ay, (double)az);
        double pitch = atan2(-(double)ax,
                             sqrt((double)ay*ay + (double)az*az));

        double Xh = mx * cos(pitch) + my * sin(roll)*sin(pitch) + mz * cos(roll)*sin(pitch);
        double Yh = my * cos(roll) - mz * sin(roll);

        double heading = atan2(Yh, Xh) * 180.0 / M_PI + 180.0 + declination_degrees;
	
	/*
        if (heading > 360.0) heading -= 360.0;
        if (heading < 0.0)   heading += 360.0;*/

        // LISSAGE (moyenne des 5 dernières valeurs)


	heading_buffer_.push_back(heading);
	if (heading_buffer_.size() > 5)
    		heading_buffer_.pop_front();

	float heading_smooth = 0.0f;

	if (!heading_buffer_.empty()) {

        bool has_low = false;
        bool has_high = false;
        for (float h : heading_buffer_) {
            if(h >= 0.0f && h <= 15.0f)
                has_low = true;
            if(h >= 345.0f && h < 360.0f)
                has_high = true;
        }

        if(has_low && has_high) {
            heading_smooth = 0.0f;  
        }

    		for (float h : heading_buffer_)
        		heading_smooth += h;
    		heading_smooth /= heading_buffer_.size();
	} else {
    		heading_smooth = heading;
		}




/*
// Ajouter la nouvelle valeur dans le buffer
    heading_buffer_.push_back(heading);
    if (heading_buffer_.size() > 5)
        heading_buffer_.pop_front();

// Calcul de la moyenne lissée
    float heading_smooth = 0.0f;

    if (!heading_buffer_.empty()) {

    // Vérifier si on a des valeurs proches de 0 et 360
        bool has_low = false;
        bool has_high = false;

        for (float h : heading_buffer_) {
            if (h >= 0.0f && h <= 15.0f)
                has_low = true;
            if (h >= 345.0f && h <= 360.0f)
                has_high = true;
        }
        if (has_low && has_high) {
            // Cas wrap-around : on considère l'angle comme 0
            heading_smooth = 0.0f;
        } else {
            // Moyenne normale
            for (float h : heading_buffer_)
                heading_smooth += h;
            heading_smooth /= heading_buffer_.size();
        }
        

    } else {
        heading_smooth = heading;
    }*/


    
/*
    heading_buffer_.push_back(heading);
    if (heading_buffer_.size() > 5)
        heading_buffer_.pop_front();

    float sum_sin = 0.0f;
    float sum_cos = 0.0f;

    for (float h : heading_buffer_) {
        float rad = h * M_PI / 180.0f;
        sum_cos += cos(rad);
        sum_sin += sin(rad);
    }

    float heading_smooth = atan2(sum_sin, sum_cos) * 180.0f / M_PI;

    if (heading_smooth < 0){
        heading_smooth += 360.0f;}*/




    

        // Publication ROS2
        std_msgs::msg::Float32 msg;
        msg.data = heading_smooth;
        //msg.data = heading;
        publisher_->publish(msg);

        RCLCPP_INFO(this->get_logger(),"Heading brut: %.2f  |  Lissé: %.2f", heading, heading_smooth);
        // RCLCPP_INFO(this->get_logger(),"Heading brut: %.2f  |  Lissé: %.2f", heading, heading_smooth);
    }

    AK09918 mag;
    ICM20600 imu;
    int32_t offx=0, offy=0, offz=0;


    std::deque<float> heading_buffer_;


    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[]) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<CompassNode>());
    rclcpp::shutdown();
    return 0;
}

