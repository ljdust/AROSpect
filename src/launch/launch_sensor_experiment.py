
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os

def generate_launch_description():
    config_path = os.path.join(
        os.getenv('AMENT_PREFIX_PATH').split(':')[0],
        'share', 'your_package_name', 'config', 'config.yaml'
    )

    return LaunchDescription([
        Node(
            package='your_package_name',
            executable='sensor',
            name='sensor1',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='sensor',
            name='sensor2',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='filter1',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='filter2',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='actuator_node',
            name='actuator',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='fusion_node',
            name='fusion',
            parameters=[config_path]
        )
    ])
