#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <gpiod.hpp>
#include <chrono>
#include <array>
#include <cmath>

///// Node pour lire un encodeur quadrature en un sens (positif) et publier l'angle en degrés ////


class EncoderNode : public rclcpp::Node
{
public:
    EncoderNode() : Node("encoder_node"), counter(0) // compteur initial à 0
    {
        publisher_ = this->create_publisher<std_msgs::msg::Float32>("/encodeur", 10); // Publisher pour l'angle en degrés dans /encodeur

        // Initialisation GPIO (ligne A sur GPIO5, ligne B sur GPIO6)
        chip = std::make_unique<gpiod::chip>("gpiochip0");
        lineA = chip->get_line(5);
        lineB = chip->get_line(6);

        //  Configurer les lignes pour détecter les deux fronts (montanst et descendants)
        lineA.request({"encA", gpiod::line_request::EVENT_BOTH_EDGES});
        lineB.request({"encB", gpiod::line_request::EVENT_BOTH_EDGES});

        // Table quadrature - pour décoder les transitions
        table = { 0, -1,  1,  0,
                  1,  0,  0, -1,
                 -1,  0,  0,  1,
                  0,  1, -1,  0 };
                  
       	/*table_inv = { 0, -1,  1,  0,
          	1,  0,  0, -1,
         	-1,  0,  0,  1,
          	0,  1, -1,  0 };*/

        // État initial des lignes A et B
        int A = lineA.get_value();
        int B = lineB.get_value();
        prev_state = (A << 1) | B; // shift à gauche de A et combinaison avec B (pour donner 0, 1, 2 ou 3)

        timer_ = this->create_wall_timer(std::chrono::nanoseconds(100),std::bind(&EncoderNode::update_encoder, this));

        RCLCPP_INFO(this->get_logger(), "Encoder node started");
    }

private:
//  Met à jour l'état de l'encodeur et publie l'angle
    void update_encoder()
    {
        gpiod::line_bulk bulk({lineA, lineB}); //   surveillance des deux lignes

        if (!bulk.event_wait(std::chrono::nanoseconds(0))) // pas d'événement, on
            return;

        for (auto& line : bulk)
            if (line.event_wait(std::chrono::nanoseconds(0))) // événement détecté
                line.event_read();

        // Lire les valeurs actuelles des lignes A et B
        int A = lineA.get_value();
        int B = lineB.get_value();
        uint8_t state = (A << 1) | B; // shift à gauche de A et combinaison avec B (pour donner 0, 1, 2 ou 3)

        // Calcul de l'index dans la table de décodage
        uint8_t index = (prev_state << 2) | state;
        int8_t step = table[index];

        if (step != 0) {
            counter += std::abs(step); // // mise à jour du compteur + toujours positif

            // Remise à zéro si dépassement d'un tour
            if (counter > 840)
                counter = 0;

            float angle_deg = counter * (360.0f / 840.0f); //z conversion du compteur en angle (360 degrés pour 840 pas)

            // Publication du message
            std_msgs::msg::Float32 msg;
            msg.data = angle_deg;
            publisher_->publish(msg);
        }

        prev_state = state; // mise à jour de l'état précédent
    }

    //  Attributs du node
    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    // Attributs pour la gestion de l'encodeur
    std::unique_ptr<gpiod::chip> chip;
    gpiod::line lineA, lineB;

    // Table de décodage des transitions
    std::array<int8_t, 16> table;
    long counter;
    uint8_t prev_state;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<EncoderNode>());
    rclcpp::shutdown();
    return 0;
}

