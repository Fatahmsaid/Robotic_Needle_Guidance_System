#include <chrono>
#include <fstream>
#include <memory>
#include <string>
#include <iostream>
#include <sstream>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"


/// Noeud pour lire l'encodeur quadrature via le module noyau gpio_counter_reel_nv ///


using namespace std::chrono_literals;

class GpioCounterReelNode : public rclcpp::Node
{
public:
  GpioCounterReelNode() : Node("gpio_counter_reel_nv_node"), path_("/sys/kernel/gpio_counter_reel_nv/angle") // chemin du fichier sysfs

  {
    // Créer le publisher et le timer
    publisher_ = this->create_publisher<std_msgs::msg::Float32>("/encodeur", 10);
    timer_ = this->create_wall_timer(10ms, std::bind(&GpioCounterReelNode::timer_callback, this));
    RCLCPP_INFO(this->get_logger(), "gpio_counter_reel_nv_node started, reading %s", path_.c_str());
  }


private:

  /// Callback du timer
  void timer_callback()
  {
    long angle_mdeg = 0;  // angle en millidegrés

    std::ifstream ifs(path_); // ouvrir le fichier sysfs
    //  Vérifier l'ouverture du fichier
    if (!ifs.is_open()) {
      RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 5000, "Could not open %s", path_.c_str());
      return;
    }

    ifs >> angle_mdeg; // lire l'angle en millidegrés

    // Vérifier la lecture
    if (ifs.fail()) {
      RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 5000, "Failed to parse angle file");
      return;
    }

    float angle_deg = static_cast<float>(angle_mdeg); // convertir en degrés

    // Publier le message
    auto msg = std_msgs::msg::Float32();
    msg.data = angle_deg;
    publisher_->publish(msg);
  }

  //  Attributs privés
  std::string path_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};



int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<GpioCounterReelNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}

