from launch import LaunchDescription
from launch.actions import TimerAction
from launch_ros.actions import Node


### Launch de lancement de l'asservissement avec la caméra ###


def generate_launch_description():

    # Noeud de l'encodeur - deux sens 
    compteur_node = Node(
        package='compteur',
        executable='affichage_compteur_reel_node',
        name='affichage_compteur_reel_node',
        output='screen'
    )

    # Noeud de commande des moteurs - asservissement caméra
    commande_node = Node(
        package='moteur',
        executable='commande_moteur_camera',
        name='commande_moteur_camera',
        output='screen'
    )

    #  #### Les délais pour pas que ça beug ####
    delayed_moteur = TimerAction(
        period=5.0, 
        actions=[commande_node]
    )

    return LaunchDescription([
        compteur_node,
        delayed_moteur
    ])

