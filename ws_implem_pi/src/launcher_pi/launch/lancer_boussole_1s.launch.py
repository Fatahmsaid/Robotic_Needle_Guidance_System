from launch import LaunchDescription
from launch.actions import TimerAction
from launch_ros.actions import Node


### Launch de lancement de l'asservissement de la boussole avec un sens unique de rotation ###


def generate_launch_description():

    # Noeud de la boussole - direction du nord
    compass_node = Node(
        package='boussole',
        executable='compass_node',
        name='compass_node',
        output='screen'
    )

    # Noeud de l'encodeur - deux sens 
    compteur_node = Node(
        package='compteur',
        executable='affichage_compteur_reel_node_v3',
        name='affichage_compteur_reel_node',
        output='screen'
    )

    # Noeud de commande des moteurs - un seul sens de rotation, lancé après 17 secondes
    commande_node = Node(
        package='moteur',
        executable='commande_moteur_boussole_1s',
        name='commande_moteur_boussole',
        output='screen'
    )
    
    #### Les délais pour pas que ça beug ####


    delayed_compteur = TimerAction(
        period=12.0, 
        actions=[compteur_node]
    )

    delayed_moteur = TimerAction(
        period=17.0, 
        actions=[commande_node]
    )

    return LaunchDescription([
        compass_node,
        delayed_compteur,
        delayed_moteur
    ])

