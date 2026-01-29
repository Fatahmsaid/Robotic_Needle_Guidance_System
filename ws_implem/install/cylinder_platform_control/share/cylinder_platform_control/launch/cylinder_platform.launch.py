from launch import LaunchDescription
from launch.actions import RegisterEventHandler, DeclareLaunchArgument
from launch.event_handlers import OnProcessExit
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    # Déclaration des arguments
    use_sim_time = LaunchConfiguration('use_sim_time', default='true')
    
    # Chemin vers les fichiers
    pkg_share = FindPackageShare('cylinder_platform_control')
    urdf_file = PathJoinSubstitution([pkg_share, 'urdf', 'cylinder_platform.urdf.xacro'])
    controllers_file = PathJoinSubstitution([pkg_share, 'config', 'controllers.yaml'])
    
    # Traitement du fichier URDF/Xacro
    robot_description_content = Command(
        [
            PathJoinSubstitution([FindExecutable(name='xacro')]),
            ' ',
            urdf_file,
        ]
    )
    
    robot_description = {'robot_description': robot_description_content}
    
    # Node Robot State Publisher
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        output='both',
        parameters=[robot_description, {'use_sim_time': use_sim_time}],
    )
    
    # Node Controller Manager
    controller_manager_node = Node(
        package='controller_manager',
        executable='ros2_control_node',
        parameters=[robot_description, controllers_file],
        output='both',
    )
    
    # RViz
    rviz_config_file = PathJoinSubstitution([pkg_share, 'config', 'view.rviz'])
    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        output='log',
        arguments=['-d', rviz_config_file],
        parameters=[{'use_sim_time': use_sim_time}],
    )
    
    # Spawner pour le Joint State Broadcaster
    joint_state_broadcaster_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['joint_state_broadcaster', '--controller-manager', '/controller_manager'],
    )
    
    # Spawner pour le Position Controller
    position_controller_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['position_controller', '--controller-manager', '/controller_manager'],
    )
    
    # Handler pour démarrer les contrôleurs après le controller_manager
    delay_joint_state_broadcaster = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=controller_manager_node,
            on_exit=[joint_state_broadcaster_spawner],
        )
    )
    
    delay_position_controller = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=joint_state_broadcaster_spawner,
            on_exit=[position_controller_spawner],
        )
    )
    
    return LaunchDescription([
        DeclareLaunchArgument(
            'use_sim_time',
            default_value='true',
            description='Use simulation time'),
        robot_state_publisher_node,
        controller_manager_node,
        rviz_node,
        delay_joint_state_broadcaster,
        delay_position_controller,
    ])
