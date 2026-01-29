#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <gpiod.hpp>
#include <chrono>
#include <array>
#include <cmath>


///// Node pour lire un encodeur quadrature en deux sens (positif et négatif) et publier l'angle en degrés ////


class EncoderNode : public rclcpp::Node
{
public:
    EncoderNode() : Node("encoder_node"), counter(0) // compteur initial à 0
    {
        // Publisher pour l'angle en degrés dans /encodeur
        publisher_ = this->create_publisher<std_msgs::msg::Float32>("/encodeur", 10);

        // Initialisation GPIO (ligne A sur GPIO5, ligne B sur GPIO6)
        chip = std::make_unique<gpiod::chip>("gpiochip0");
        lineA = chip->get_line(5);
        lineB = chip->get_line(6);

        // Configurer les lignes pour détecter les deux fronts (montanst et descendants)
        lineA.request({"encA", gpiod::line_request::EVENT_BOTH_EDGES});
        lineB.request({"encB", gpiod::line_request::EVENT_BOTH_EDGES});

        // Table quadrature - pour décoder les transitions
        table = { 0, -1,  1,  0,
                  1,  0,  0, -1,
                 -1,  0,  0,  1,
                  0,  1, -1,  0 };
             
        // Table quadrature inverse - pour décoder les transitions
       	/*table_inv = { 0, -1,  1,  0,
          	1,  0,  0, -1,
         	-1,  0,  0,  1,
          	0,  1, -1,  0 };*/


        // État initial des lignes A et B
        int A = lineA.get_value();
        int B = lineB.get_value();
        prev_state = (A << 1) | B; // shift à gauche de A et combinaison avec B (pour donner 0, 1, 2 ou 3) - pour voir quel état on était

        // Timer pour vérifier les événements toutes les 1 ms
         timer_ = this->create_wall_timer(std::chrono::milliseconds(1),std::bind(&EncoderNode::update_encoder, this));

        RCLCPP_INFO(this->get_logger(), "Encoder node started");
    }

private:
    void update_encoder()
    {
        gpiod::line_bulk bulk({lineA, lineB}); // regroupe les deux lignes pour l'attente d'événements

        if (!bulk.event_wait(std::chrono::nanoseconds(0))) // pas d'événement, on sort
            return;

        for (auto& line : bulk) // pour chaque ligne dans le bulk (on sait qu'il n'y en a que 2)
            if (line.event_wait(std::chrono::nanoseconds(0)))
                line.event_read();

        // État initial des lignes A et B
        int A = lineA.get_value();
        int B = lineB.get_value();
        uint8_t state = (A << 1) | B; // shift à gauche de A et combinaison avec B (pour donner 0, 1, 2 ou 3) - pour voir quel état on était

        uint8_t index = (prev_state << 2) | state; // combine prev_state et state pour obtenir un index entre 0 et 15
        int8_t step = table[index]; // obtenir le pas à ajouter au compteur à partir de la table

         // Met à jour le compteur et publie l'angle si un pas a été détecté
        if (step != 0) {
            counter += step;   // mise à jour du compteur

            // Remise à zéro si dépassement d'un tour
            if (std::abs(counter) > 840) 
                counter = 0;

            float angle_deg = counter * (360.0f / 840.0f); // conversion du compteur en angle (360 degrés pour 840 pas)

            // Publication du message
            std_msgs::msg::Float32 msg;
            msg.data = angle_deg;
            publisher_->publish(msg);
        }

        prev_state = state; // mise à jour de l'état précédent
    }

    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::unique_ptr<gpiod::chip> chip;
    gpiod::line lineA, lineB;

    std::array<int8_t, 16> table; // table de décodage des transitions
    //std::array<int8_t, 16> table_inv; // table de décodage des transitions inverse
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

