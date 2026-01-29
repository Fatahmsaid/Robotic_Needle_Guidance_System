#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32_multi_array.hpp>
#include <std_msgs/msg/int32.hpp>
#include <std_msgs/msg/float32.hpp>

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <cmath>


/// Noued pour commander le moteur de la caméra en fonction du suivi visuel  /////


class commande_moteur_camera : public rclcpp::Node
{
public:
    commande_moteur_camera() : Node("commande_moteur_camera"), encodeur_(0), black_dx_(0) // Initialisation class et nos chèrs attributs
    {

        // Ouverture du bus I2C 1 et vérification
        i2c_fd_ = open("/dev/i2c-1", O_RDWR);
        if (i2c_fd_ < 0) {
            RCLCPP_FATAL(get_logger(), "Impossible d'ouvrir /dev/i2c-1");
            rclcpp::shutdown();
            return;
        }

        // Connexion au device I2C à l'adresse I2C_ADDR
        // /// les communications I2C que je fais, c’est avec CE périphérique-LÀ : I2C_ADDR
        if (ioctl(i2c_fd_, I2C_SLAVE, I2C_ADDR) < 0) {
            RCLCPP_FATAL(get_logger(), "Impossible de se connecter au device I2C");
            rclcpp::shutdown();
            return;
        }


/// Nos  abonnements aux topics  pour asservir l'un avec l'autre
        sub_encodeur_ = create_subscription<std_msgs::msg::Float32>("/encodeur", 10, std::bind(&commande_moteur_camera::encodeur_callback, this, std::placeholders::_1));

        sub_black_ = create_subscription<std_msgs::msg::Int32MultiArray>("/black_pixel_center_pos", 10, std::bind(&commande_moteur_camera::black_callback, this, std::placeholders::_1));

        timer_ = create_wall_timer(std::chrono::milliseconds(50), std::bind(&commande_moteur_camera::process_control, this));

        RCLCPP_INFO(get_logger(), "Controle visuel I2C demarre");
    }


    /// Toujours Beerus Sama !
    ~commande_moteur_camera()
    {
        close(i2c_fd_);
    }



private:

    /// Cf la commande en photo sur gitlab issues
    static constexpr uint8_t I2C_ADDR = 0x14;
    static constexpr uint8_t DIR_STOP  = 0x00;
    static constexpr uint8_t DIR_LEFT  = 0x02;
    static constexpr uint8_t DIR_RIGHT = 0x03;


    // Nos paramètres d'asservissement
    const int deadband_ = 30; // zone morte pour ne pas osciller inutilement
    const int max_angle_ = 50;          // butée logicielle
    const uint16_t fixed_speed_ = 0x3300; // vitesse constante pour le suivi

    // Nos attributs privés
    int i2c_fd_;
    float encodeur_;
    int black_dx_;

    rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_encodeur_;
    rclcpp::Subscription<std_msgs::msg::Int32MultiArray>::SharedPtr sub_black_;
    rclcpp::TimerBase::SharedPtr timer_;


    /// callbacks de réception des messages
    void encodeur_callback(const std_msgs::msg::Float32::SharedPtr msg)
    {
        encodeur_ = msg->data;
    }

    void black_callback(const std_msgs::msg::Int32MultiArray::SharedPtr msg)
    {
        if (!msg->data.empty())
            black_dx_ = msg->data[0];
    }


    ///  Notre boucle de contrôle principale ///
    void process_control()
    {


        uint8_t desired_dir = DIR_STOP; // direction par défaut
        uint16_t desired_speed = 0x0000; // vitesse par défaut (d'arrêt)

        // commande en fonction de la position du barycentre des pixels noir
        if (black_dx_ > deadband_) {
            desired_dir = DIR_RIGHT;
            desired_speed = fixed_speed_;
        }
        else if (black_dx_ < -deadband_) {
            desired_dir = DIR_LEFT;
            desired_speed = fixed_speed_;
        }

        // jksk
        uint8_t final_dir = DIR_STOP;
        uint16_t final_speed = 0x0000;

        // proche butée droite : on autorise seulement retour gauche
        if (encodeur_ >= max_angle_) {
            if (desired_dir == DIR_RIGHT) {
                final_dir = desired_dir;
                final_speed = desired_speed;
            }
        }
        // proche butée gauche : on autorise seulement retour droite
        else if (encodeur_ <= -max_angle_) {
            if (desired_dir == DIR_LEFT) {
                final_dir = desired_dir;
                final_speed = desired_speed;
            }
        }

        // sinon pas de butée atteinte : on applique la commande désirée
        else {
            final_dir = desired_dir;
            final_speed = desired_speed;
        }

        // Envoi de la commande au moteur via I2C
        uint8_t buffer[3];  // préparation du buffer I2C
        buffer[0] = final_dir; // direction
        buffer[1] = final_speed & 0xFF; // partie basse de la vitesse - on garde que les 8 bits de poids faible 
        buffer[2] = (final_speed >> 8) & 0xFF; // partie haute de la vitesse - on décale de 8 bits à droite et on garde les 8 bits de poids faible

        if (write(i2c_fd_, buffer, 3) != 3)
            RCLCPP_ERROR(get_logger(), "Erreur écriture I2C");

        RCLCPP_INFO(get_logger(),"Angle=%.2f | dx=%d | desired=0x%02X | final=0x%02X", encodeur_, black_dx_, desired_dir, final_dir);
    }
};



int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<commande_moteur_camera>());
    rclcpp::shutdown();
    return 0;
}

