
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch.actions import TimerAction
import os

def generate_launch_description():
    config_path = os.path.join(
        os.getenv('AMENT_PREFIX_PATH').split(':')[0],
        'share', 'your_package_name', 'config', 'autoware.yaml'
    )

    return LaunchDescription([
        Node(
            package='your_package_name',
            executable='actuator_node',
            name='VehicleDBWSystem',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='actuator_node',
            name='TestLog',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='PointsTransformerFront',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='PointsTransformerRear',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='PointCloudFusion',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='RayGroundFilter',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='VoxelGridDownsampler',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='EuclideanClusterDetector',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='ObjectCollisionEstimator',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='PointCloudMapLoader',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='NDTLocalizer',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='Lanelet2GlobalPlanner',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='Lanelet2MapLoader',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='ParkingPlanner',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='LanePlanner',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='MPCController',
            parameters=[config_path]
        ),
        Node(
            package='your_package_name',
            executable='filter_node',
            name='VehicleInterface',
            parameters=[config_path]
        ),
        TimerAction(  # Delay 3 seconds before second node
        period=3.0,
        actions=[
            Node(
                package='your_package_name',
                executable='sensor',
                name='RearLidarDriver',
                parameters=[config_path]
            ),
            Node(
                package='your_package_name',
                executable='sensor',
                name='FrontLidarDriver',
                parameters=[config_path]
            ),
            Node(
            package='your_package_name',
            executable='sensor',
            name='PointCloudMap',
            parameters=[config_path]
            ),
            Node(
                package='your_package_name',
                executable='fusion_node',
                name='BehaviorPlanner',
                parameters=[config_path]
            )
        ])
    ])
