#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include <vector>
#include <cmath>

///// Noeud qui convertit les valeurs de l'encodeur (degrés) en radians pour le contrôleur de l'aiguille (aiguille verte) //////

class EncoderToNeedle : public rclcpp::Node
{
public:
    EncoderToNeedle() : Node("encoder_to_needle")
    {
        // Publisher sur le topic (controller) /needle_controller/commands
        pub_ = this->create_publisher<std_msgs::msg::Float64MultiArray>("/needle_controller/commands", 10);

        // Subscriber sur le topic /encodeur
        sub_ = this->create_subscription<std_msgs::msg::Float32>("/encodeur", 10,std::bind(&EncoderToNeedle::encoder_callback, this, std::placeholders::_1));

        RCLCPP_INFO(this->get_logger(), "Encoder-to-Needle node started");
    }

private:
    void encoder_callback(const std_msgs::msg::Float32::SharedPtr msg)
    {
        // Conversion degrés -> radians
        double angle_rad = msg->data * M_PI / 180.0;

        // Préparer le message Float64MultiArray
        std_msgs::msg::Float64MultiArray out_msg;
        out_msg.data = {angle_rad};

        pub_->publish(out_msg);

        RCLCPP_INFO(this->get_logger(), "Deg: %.2f -> Rad: %.4f", msg->data, angle_rad);
    }


    rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr pub_;
    rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_;
};


int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<EncoderToNeedle>());
    rclcpp::shutdown();
    return 0;
}

