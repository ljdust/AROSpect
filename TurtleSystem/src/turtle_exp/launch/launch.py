# launch/turtlesim_experiment.launch.py
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.parameter_descriptions import ParameterValue
from launch.actions import TimerAction
import os

def generate_launch_description():
    config = os.path.join(
        "/home/ldt01/Documents/Turtle_AROSpect2/src/turtle_exp/config/config.yaml"
        #get_package_share_directory("turtle_exp"), "config", "config.yaml"
    )

    return LaunchDescription([
        Node(package='turtlesim', executable='turtlesim_node', name='sim'),
        Node(package='turtle_exp', executable='spawner_node', name='spawner_node',
               parameters=[config]),
        TimerAction(
          period=1.1,   # wait 3 seconds
          actions=[
          Node(package='turtle_exp', executable='controller_node', name='controller_node',
               parameters=[config]),
          ]),
          TimerAction(
          period=1.2,   # wait 3 seconds
          actions=[
          Node(package='turtle_exp', executable='collision_monitor_node', name='collision_monitor_node',
               parameters=[config]),
          ]),
          TimerAction(
          period=1.4,   # wait 3 seconds
          actions=[
          Node(package='turtle_exp', executable='path_planner_node', name='path_planner_node',
               parameters=[config]),
          ]),
          TimerAction(
          period=2.0,   # wait 3 seconds
          actions=[
          Node(package='turtle_exp', executable='target_generator_node', name='target_generator_node',
               parameters=[config]),
          #Node(package='turtle_exp', executable='logger_node', name='logger_node',
          #     parameters=[config]),
          ])
    ])
