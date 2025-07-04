from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='your_package_name',  # Replace with your actual package name
            executable='sensor_1',
            name='sensor_1',
            output='screen',
            parameters=['config/config.yaml']
        )
    ])

