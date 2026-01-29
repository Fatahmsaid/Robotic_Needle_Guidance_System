from launch import LaunchDescription
from launch.actions import TimerAction
from launch_ros.actions import Node
from launch.substitutions import Command
from ament_index_python.packages import get_package_share_directory
import os



def generate_launch_description():
    pkg_share = get_package_share_directory("robot_boussole") # Nom du package
    urdf_file = os.path.join(pkg_share, "urdf", "boussole.urdf.xacro") # Chemin vers le fichier URDF
    controllers_file = os.path.join(pkg_share, "config", "controllers.yaml")   # Chemin vers le fichier de contrôleurs
    rviz_config_file = os.path.join(pkg_share, "config", "boussole.rviz") # Chemin vers le fichier de configuration RViz
    
    robot_desc = Command(["xacro ", urdf_file]) # Génération de la description du robot à partir du fichier xacro
    

    # Noeud robot_state_publisher
    robot_state_publisher = Node( 
        package="robot_state_publisher",
        executable="robot_state_publisher",
        name="robot_state_publisher",
        output="screen",
        parameters=[{"robot_description": robot_desc, "publish_frequency": 30.0}]
    )
    
    # Noeud controller_manager
    controller_manager = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[{"robot_description": robot_desc}, controllers_file],
        output="screen"
    )
    
    # Lancement des contrôleurs avec délais
    spawn_joint_state_broadcaster = TimerAction(
        period=2.0,
        actions=[
            Node(
                package="controller_manager",
                executable="spawner",
                arguments=["joint_state_broadcaster", "--controller-manager", "/controller_manager"],
                output="screen"
            )
        ]
    )
    
    # Lancement des deux contrôleurs avec délais

    spawn_needle_controller = TimerAction(
        period=4.0,
        actions=[
            Node(
                package="controller_manager",
                executable="spawner",
                arguments=["needle_controller", "--controller-manager", "/controller_manager"],
                output="screen"
            )
        ]
    )
    
    spawn_nord_controller = TimerAction(
        period=5.0,
        actions=[
            Node(
                package="controller_manager",
                executable="spawner",
                arguments=["nord_controller", "--controller-manager", "/controller_manager"],
                output="screen"
            )
        ]
    )


    # Lancement de RViz avec délai de 7 secondes
    
    rviz_node = TimerAction(
        period=7.0,
        actions=[
            Node(
                package="rviz2",
                executable="rviz2",
                name="rviz2",
                output="screen",
                arguments=["-d", rviz_config_file]
            )
        ]
    )



    # Lancement des noeuds des noeuds ponts : réel <--> simulation 
    
    encoder_node = TimerAction(
        period=9.0,
        actions=[
            Node(
                package="robot_boussole",
                executable="encoder_to_needle_node",
                name="encoder_to_needle_node",
                output="screen"
            )
        ]
    )


    nord_node = TimerAction(
        period=15.0,
        actions=[
            Node(
                package="robot_boussole",
                executable="valeur_nord_to_nord_node",
                name="valeur_nord_to_nord_node",
                output="screen"
            )
        ]
    )
    
    # Renvoie de la description du lancement
    return LaunchDescription([
        robot_state_publisher,
        controller_manager,
        spawn_joint_state_broadcaster,
        spawn_needle_controller,
        spawn_nord_controller,
        rviz_node,
        encoder_node,
        nord_node,
    ])