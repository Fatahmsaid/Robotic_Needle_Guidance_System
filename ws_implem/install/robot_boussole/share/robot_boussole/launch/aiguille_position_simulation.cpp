#include <gpiod.hpp>
#include <iostream>
#include <chrono>
#include <thread>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

int main(int argc, char **argv) {
    // Initialiser ROS2
    rclcpp::init(argc, argv);
    auto node = rclcpp::Node::make_shared("aiguille_position");
    auto publisher = node->create_publisher<std_msgs::msg::Float64MultiArray>(
        "/needle_controller/commands", 10);

    // Ouvre la puce GPIO
    gpiod::chip chip("gpiochip0");

    // Ligne 5 = signal encodeur, Ligne 6 = direction
    gpiod::line line5 = chip.get_line(5);
    gpiod::line line6 = chip.get_line(6);

    // Configurer GPIO5 pour détecter uniquement les fronts montants
    line5.request({"gpio5_counter", gpiod::line_request::EVENT_RISING_EDGE});
    
    

    // Configurer GPIO6 comme entrée simple
    line6.request({"gpio6_direction", gpiod::line_request::DIRECTION_INPUT});

    int counter = 0;
    std::cout << "Listening on GPIO5 (rising edges) and GPIO6 (direction)...\n";

    // Facteur de conversion : 1 tick = 1 degré par exemple → en radian
    // Ici tu peux adapter selon ton encodeur (nombre de ticks par tour)
    const double ticks_to_rad = 2.0 * M_PI / 360.0; // exemple : 1 tick = 1°

    while (rclcpp::ok()) {
        gpiod::line_event event5;

        // Attendre un front montant sur GPIO5
        if (line5.event_wait(std::chrono::milliseconds(100))) {
            event5 = line5.event_read();

            // Lire l'état actuel de GPIO6
            int direction = line6.get_value();

            if (direction == 1) {
                counter++; // incrémente si GPIO6 = 1
            } else {
                counter--; // décrémente si GPIO6 = 0
            }

            double angle_rad = counter * ticks_to_rad; // conversion en radian

            std::cout << "GPIO5 rising edge! Direction = "
                      << (direction ? "UP" : "DOWN")
                      << ", Counter = " << counter
                      << ", Angle (rad) = " << angle_rad << std::endl;

            // Publier sur le topic ROS2
            auto msg = std_msgs::msg::Float64MultiArray();
            msg.data.push_back(angle_rad); // on met la valeur convertie
            publisher->publish(msg);
        }

        // Event loop ROS2 (utile si tu as d'autres callbacks)
        rclcpp::spin_some(node);
    }

    rclcpp::shutdown();
    return 0;
}

