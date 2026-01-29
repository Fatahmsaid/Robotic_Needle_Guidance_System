#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <gpiod.hpp>
#include <thread>
#include <array>
#include <cmath>

///// Node pour lire un encodeur quadrature en un sens (positif) + correction offset ////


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

        // Table de décodage des transitions (16 entrées)
        table = { 0, -1,  1,  0,
                  1,  0,  0, -1,
                 -1,  0,  0,  1,
                  0,  1, -1,  0 };

        // État initial des lignes A et B
        int A = lineA.get_value();
        int B = lineB.get_value();
        prev_state = (A << 1) | B; // shift à gauche de A et combinaison avec B (pour donner 0, 1, 2 ou 3) - pour voir quel état on était

        // Lancement du thread d'encodage
        running_ = true;    
        encoder_thread_ = std::thread(&EncoderNode::encoder_loop, this);

        RCLCPP_INFO(this->get_logger(), "Encoder node started (interrupt mode)");
    }

    // Destructor pour arrêter le thread proprement
    ~EncoderNode()
    {
        running_ = false;
        if (encoder_thread_.joinable())
            encoder_thread_.join();
    }

private:

    // Boucle principale du thread d'encodage
    void encoder_loop()
    {
        gpiod::line_bulk bulk({lineA, lineB}); // regroupe les deux lignes pour l'attente d'événements

        // Boucle tant que le node tourne
        while (rclcpp::ok() && running_)
        {
            // Attente bloquante d’un front
            if (!bulk.event_wait(std::chrono::seconds(1)))
                continue;

            for (auto& line : bulk) // pour chaque ligne dans le bulk (on sait qu'il n'y en a que 2)
                if (line.event_wait(std::chrono::nanoseconds(0)))
                    line.event_read();

            process_encoder();
        }
    }

    // Traite les changements d'état de l'encodeur
    void process_encoder()
    {
        // État initial des lignes A et B
        int A = lineA.get_value();  
        int B = lineB.get_value();
        uint8_t state = (A << 1) | B; // shift à gauche de A et combinaison avec B (pour donner 0, 1, 2 ou 3) - pour voir quel état on était

        
        uint8_t index = (prev_state << 2) | state; // combine prev_state et state pour obtenir un index entre 0 et 15
        int8_t step = table[index]; // obtenir le pas à ajouter au compteur à partir de la table

         // Met à jour le compteur et publie l'angle si un pas a été détecté

        if (step != 0)
        {
            counter += std::abs(step); // mise à jour du compteur + toujours positif

            if (std::abs(counter) > 840)
                counter = 15; // Correction du retard

            float angle_deg = counter * (360.0f / 840.0f); // conversion du compteur en angle (360 degrés pour 840 pas)

            // Publication du message
            std_msgs::msg::Float32 msg;
            msg.data = angle_deg;
            publisher_->publish(msg);
        }

        prev_state = state; // mise à jour de l'état précédent
    }

    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr publisher_;

    // Attributs pour la gestion de l'encodeur
    std::unique_ptr<gpiod::chip> chip;
    gpiod::line lineA, lineB;

    // Table de décodage des transitions
    std::array<int8_t, 16> table;
    long counter;
    uint8_t prev_state;

    // Thread pour l'encodage
    std::thread encoder_thread_;
    bool running_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<EncoderNode>());
    rclcpp::shutdown();
    return 0;
}
