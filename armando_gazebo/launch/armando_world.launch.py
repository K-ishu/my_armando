from launch import LaunchDescription
from launch.actions import (
    DeclareLaunchArgument,
    IncludeLaunchDescription,
    RegisterEventHandler,
    SetEnvironmentVariable
)
from launch.conditions import IfCondition
from launch.event_handlers import OnProcessExit
from launch.substitutions import Command, LaunchConfiguration, PathJoinSubstitution, PythonExpression
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare

from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    controller_type = LaunchConfiguration('controller_type')

    armando_description_path = get_package_share_directory('armando_description')
    gazebo_resource_path = os.path.dirname(armando_description_path)

    xacro_file = os.path.join(
        armando_description_path,
        'urdf',
        'armando.urdf.xacro'
    )

    robot_description = {
        'robot_description': Command(['xacro ', xacro_file])
    }

    controller_type_arg = DeclareLaunchArgument(
        'controller_type',
        default_value='position',
        choices=['position', 'trajectory'],
        description='Select position or trajectory controller'
    )

    set_gz_resource_path = SetEnvironmentVariable(
        name='GZ_SIM_RESOURCE_PATH',
        value=gazebo_resource_path
    )

    set_ign_resource_path = SetEnvironmentVariable(
        name='IGN_GAZEBO_RESOURCE_PATH',
        value=gazebo_resource_path
    )

    gazebo_launch = IncludeLaunchDescription(
        PathJoinSubstitution([
            FindPackageShare('ros_gz_sim'),
            'launch',
            'gz_sim.launch.py'
        ]),
        launch_arguments={
            'gz_args': '-r empty.sdf'
        }.items()
    )

    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[robot_description]
    )

    spawn_armando_node = Node(
        package='ros_gz_sim',
        executable='create',
        name='spawn_armando',
        output='screen',
        arguments=[
            '-topic', '/robot_description',
            '-name', 'armando',
            '-z', '0.2'
        ]
    )

    joint_state_broadcaster_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=[
            'joint_state_broadcaster',
            '--controller-manager',
            '/controller_manager'
        ],
        output='screen'
    )

    position_controller_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=[
            'position_controller',
            '--controller-manager',
            '/controller_manager'
        ],
        output='screen',
        condition=IfCondition(
            PythonExpression(["'", controller_type, "' == 'position'"])
        )
    )

    trajectory_controller_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=[
            'joint_trajectory_controller',
            '--controller-manager',
            '/controller_manager'
        ],
        output='screen',
        condition=IfCondition(
            PythonExpression(["'", controller_type, "' == 'trajectory'"])
        )
    )

    camera_bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        name='camera_bridge',
        output='screen',
        arguments=[
            '/camera@sensor_msgs/msg/Image@gz.msgs.Image',
            '/camera_info@sensor_msgs/msg/CameraInfo@gz.msgs.CameraInfo'
        ]
    )

    delay_controllers = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=spawn_armando_node,
            on_exit=[
                joint_state_broadcaster_spawner,
                position_controller_spawner,
                trajectory_controller_spawner
            ]
        )
    )

    return LaunchDescription([
        controller_type_arg,
        set_gz_resource_path,
        set_ign_resource_path,
        gazebo_launch,
        robot_state_publisher_node,
        spawn_armando_node,
        delay_controllers,
        camera_bridge
    ])
