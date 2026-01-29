#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32_multi_array.hpp>
#include <opencv2/opencv.hpp>

#include <deque>  // pour le buffer de lissage
#include <numeric>  // accumulate


////// Noeud (opencv) qui capture les images de la caméra, détecte le pixel noir et publie la position lissée du centre du pixel noir par rapport au centre de l'image //////

class CameraNode : public rclcpp::Node
{
public:
    CameraNode() : Node("camera_node")
    {

        // Publisher sur le topic /black_pixel_center_pos : offset lissé pixels noir vs centre image
        publisher_ = this->create_publisher<std_msgs::msg::Int32MultiArray>("/black_pixel_center_pos", 10);

        cap_.open(0); // à adapter selon le port utilisé (0 pour rasbery pi)

         // vérification ouverture caméra
        if (!cap_.isOpened()) {
            RCLCPP_ERROR(this->get_logger(), "Impossible d'ouvrir la caméra");
            rclcpp::shutdown();
        }

        // Timer pour capturer et traiter les images : toutes les 50 ms
        timer_ = this->create_wall_timer(std::chrono::milliseconds(50),std::bind(&CameraNode::process_frame, this));
    }

private:

    // Paramètres du lissage
    std::deque<int> dx_buffer_;  // lissage en x
    std::deque<int> dy_buffer_; // lissage en y (inutile ici, mais tkt on sait jamais)
    const size_t window_size_ = 5;   // augmente = plus stable, mais plus lent

    // Fonction de lissage par moyenne mobile
    int moving_average(std::deque<int>& buffer, int new_value)
    {
        buffer.push_back(new_value); // ajouter nouvelle valeur
        if (buffer.size() > window_size_) // maintenir taille fenêtre
            buffer.pop_front(); // supprimer plus ancienne valeur

        int sum = std::accumulate(buffer.begin(), buffer.end(), 0); // calculer la somme des valeurs du buffer afin de faire une moyenne mobile, c'est une boucle for mais en mieux
        return sum / static_cast<int>(buffer.size()); // moyenne
    }

    // Traitement d'une frame
    void process_frame()
    {
        cv::Mat frame; // capture image (transfo en matrice)
        cap_ >> frame; // lire frame


        // Vérification frame vide
        if (frame.empty()) {
            RCLCPP_WARN(this->get_logger(), "Frame vide");
            return;
        }

        /// caractéristiques de notre image
        int width  = frame.cols;
        int height = frame.rows;

        int cx_cam = width / 2;
        int cy_cam = height / 2;

        // Transfo en niveaux de gris
        cv::Mat gray;
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

        // Binarisation : noir -> blanc dans le masque
        cv::Mat black_mask;
        int threshold_value = 60; // meilleure valeur trouvée
        cv::threshold(gray, black_mask, threshold_value, 255, cv::THRESH_BINARY_INV);


        // Nettoyage bruit : cf cours du prof de traitement d'images ROB4
        cv::erode(black_mask, black_mask, cv::Mat(), cv::Point(-1,-1), 2);
        cv::dilate(black_mask, black_mask, cv::Mat(), cv::Point(-1,-1), 2);

        cv::Moments m = cv::moments(black_mask, true);  // Moments -> barycentre des pixels blancs (enfait noirs dans l'image originale)


        // Si on a détecté des pixels noirs
        if (m.m00 > 0) {
            int cx_black = static_cast<int>(m.m10 / m.m00); // coordonnée x du centre des pixels noirs
            int cy_black = static_cast<int>(m.m01 / m.m00); // coordonnée y du centre des pixels noirs


            //////// Calcul de l'offset brut en c et en y ////////
            int dx_raw = cx_black - cx_cam;
            int dy_raw = cy_black - cy_cam;

            //  Le lissage 
            int dx_smooth = moving_average(dx_buffer_, dx_raw);
            int dy_smooth = moving_average(dy_buffer_, dy_raw);

            // Prep du message et publication
            std_msgs::msg::Int32MultiArray msg;
            msg.data = {dx_smooth, dy_smooth};
            publisher_->publish(msg);

            /*RCLCPP_INFO(this->get_logger(),
                        "RAW dx=%d dy=%d | SMOOTH dx=%d dy=%d",
                        dx_raw, dy_raw, dx_smooth, dy_smooth);*/



            // Ajout de la bête d'annimation pour voir des choses à l'écran     
           /* cv::circle(frame, {cx_black, cy_black}, 5, {0, 255, 0}, -1);
            cv::circle(frame, {cx_cam, cy_cam}, 5, {255, 0, 0}, -1);
            cv::line(frame, {cx_cam, cy_cam}, {cx_black, cy_black},{0, 255, 255}, 2); */
        }

        // Affichage des images pour debug 
        // Faut les enlever sur la rasberyaary pi sinon ça plante (car ubuntu 24.04 sans interface graphique)
        /*cv::imshow("Camera", frame);
        cv::imshow("Gray", gray);
        cv::imshow("Black Mask", black_mask);
        cv::waitKey(1);*/
    }

    
    rclcpp::Publisher<std_msgs::msg::Int32MultiArray>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    cv::VideoCapture cap_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<CameraNode>());
    rclcpp::shutdown();
    return 0;
}

