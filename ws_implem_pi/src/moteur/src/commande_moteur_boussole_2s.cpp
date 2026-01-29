#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <cmath>


/////  Noued pour commander le moteur en fonction de la boussole - Dans les deux sens de rotation (positif et négatif)  /////


class commande_moteur_boussole : public rclcpp::Node
{
public:
commande_moteur_boussole() : Node("asservissement_nord_node"), encodeur_(0.0f), nord_(0.0f) //Initialisation class et nos chèrs attributs
{

i2c_fd_ = open("/dev/i2c-1", O_RDWR); // Ouvre le bus I2C 1 (voir la commande dans gitlab issues)

// Vérification de l'ouverture du bus I2C et vérification
if (i2c_fd_ < 0) {
RCLCPP_FATAL(get_logger(), "Impossible d'ouvrir /dev/i2c-1");
rclcpp::shutdown();
return;
}


// Connexion au device I2C à l'adresse I2C_ADDR
/// les communications I2C que je fais, c’est avec CE périphérique-LÀ : I2C_ADDR

    if (ioctl(i2c_fd_, I2C_SLAVE, I2C_ADDR) < 0) {
        RCLCPP_FATAL(get_logger(), "Impossible de se connecter au device I2C");
        rclcpp::shutdown();
        return;
    }


    // /// Nos  abonnements aux topics  pour asservir l'un avec l'autre

    sub_encodeur_ = create_subscription<std_msgs::msg::Float32>(
        "/encodeur", 10,
        std::bind(&commande_moteur_boussole::encodeur_callback, this, std::placeholders::_1));

    sub_nord_ = create_subscription<std_msgs::msg::Float32>(
        "/valeur_nord", 10,
        std::bind(&commande_moteur_boussole::nord_callback, this, std::placeholders::_1));

    timer_ = create_wall_timer(
        std::chrono::milliseconds(50),
        std::bind(&commande_moteur_boussole::control_loop, this));

    RCLCPP_INFO(get_logger(), "Asservissement nord demarre");
}

// Breerus Sama
~commande_moteur_boussole()
{
    close(i2c_fd_);
}


private:

// // Cf la commande en photo sur gitlab issues
static constexpr uint8_t I2C_ADDR = 0x14;
static constexpr uint8_t DIR_STOP  = 0x00;
static constexpr uint8_t DIR_LEFT  = 0x02;
static constexpr uint8_t DIR_RIGHT  = 0x03;

// Nos paramètres d'asservissement
const float tolerance_deg_ = 10.0f;
const uint16_t speed_cmd_ = 0x3300;

// Nos attributs privés
int i2c_fd_;
float encodeur_;
float nord_;

rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_encodeur_;
rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_nord_;
rclcpp::TimerBase::SharedPtr timer_;


/// les callbask de nos topic (classique)
void encodeur_callback(const std_msgs::msg::Float32::SharedPtr msg)
{
    encodeur_ = msg->data;
}

void nord_callback(const std_msgs::msg::Float32::SharedPtr msg)
{
    nord_ = msg->data;
}


// boucle de contrôle
void control_loop()
{
    float erreur = nord_ - encodeur_; // calcul errerur d'asservissement

    uint8_t dir = DIR_STOP; // pour l'arreter
    uint16_t speed = 0x0000; // pareil


    // Controle double sens  (positif et négatif)
    if (std::fabs(erreur) > tolerance_deg_) {

        //dir = DIR_LEFT;
        dir = (erreur > 0.0f) ? DIR_LEFT : DIR_RIGHT;
        speed = speed_cmd_;
    }


    // Envoi de la commande au moteur via I2C
    uint8_t buffer[3]; 
    buffer[0] = dir; // direction
    buffer[1] = speed & 0xFF; // partie basse de la vitesse - on garde que les 8 bits de poids faible
    buffer[2] = (speed >> 8) & 0xFF; // partie haute de la vitesse - on décale de 8 bits à droite et on garde les 8 bits de poids faible


    // écriture I2C
    if (write(i2c_fd_, buffer, 3) != 3)
        RCLCPP_ERROR(get_logger(), "Erreur écriture I2C");

    // Affichage des infos
    RCLCPP_INFO(get_logger(),"Nord=%.2f | Angle=%.2f | Erreur=%.2f | Dir=0x%02X",nord_, encodeur_, erreur, dir);
}


};

int main(int argc, char * argv[])
{
rclcpp::init(argc, argv);
rclcpp::spin(std::make_shared<commande_moteur_boussole>());
rclcpp::shutdown();
return 0;
}

