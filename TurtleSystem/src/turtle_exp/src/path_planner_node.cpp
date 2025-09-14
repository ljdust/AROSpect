// src/path_planner_node.cpp
#include <rclcpp/rclcpp.hpp>
#include <turtlesim/msg/pose.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <unordered_map>
#include <cmath>
#include <thread>
#include <chrono>

class PathPlannerNode : public rclcpp::Node {
public:
  PathPlannerNode() : Node("path_planner") {
    num_turtles_ = declare_parameter<int>("num_turtles", 3);
    planner_delay_ms_ = declare_parameter<int>("planner_delay_ms", 0);
    max_speed_ = declare_parameter<double>("planner_max_speed", 1.5);
    target_period_ms_ = declare_parameter<int>("target_check_period_ms", 50);
    TAU = 2.0 * M_PI;

    for (int i = 1; i <= num_turtles_; ++i) {
      std::string name = "turtle" + std::to_string(i);
      auto sub_pose = create_subscription<turtlesim::msg::Pose>(
        "/" + name + "/pose", 10, [this, name](turtlesim::msg::Pose::SharedPtr p){ poses_[name] = *p; });

      auto sub_target = create_subscription<geometry_msgs::msg::PointStamped>(
        "/" + name + "/target", 10, [this, name](geometry_msgs::msg::PointStamped::SharedPtr t){ targets_[name] = *t; RCLCPP_INFO(get_logger(), "[%s] new target received (%.2f, %.2f)", name.c_str(), targets_[name].point.x, targets_[name].point.y); });

      auto pub = create_publisher<geometry_msgs::msg::TwistStamped>("/" + name + "/cmd_vel_desired", 10);

      pose_subs_.push_back(sub_pose);
      target_subs_.push_back(sub_target);
      pubs_[name] = pub;
    }

    timer_ = create_wall_timer(
      std::chrono::milliseconds(target_period_ms_), [this](){ this->plan_step(); });
  }

private:


 double wrapTo2Pi(double a) {
  a = std::fmod(a, TAU);
  if (a < 0.0) a += TAU;
  return a;
}

// CCW-only heading error in [0, 2π)
 double ccwHeadingError(double current, double goal) {
  current = wrapTo2Pi(current);
  goal    = wrapTo2Pi(goal);
  double err = goal - current;   // raw difference
  if (err < 0.0) err += TAU;     // wrap to [0, 2π)
  return err;
}


  void plan_step() {
    for (const auto& kv : poses_) {
      const auto& name = kv.first;
      if (!targets_.count(name)) continue;

      const auto& pose = poses_.at(name);
      const auto& tgt  = targets_.at(name);

      double dx = tgt.point.x - pose.x;
      double dy = tgt.point.y - pose.y;
      double dist = std::hypot(dx, dy);
      double theta = std::atan2(dy, dx);
      //double heading_error = theta - pose.theta;
      double heading_error = ccwHeadingError(pose.theta, theta);

      geometry_msgs::msg::TwistStamped out;
      out.header.stamp = now();
      out.header.frame_id = "map";
      //out.twist.linear.x  = std::min(max_speed_, dist);
      //out.twist.angular.z = abs(1.0 * heading_error); // simple P-control // 2.0 before

      /*if (std::fabs(heading_error) > 4) {
        //RCLCPP_INFO(get_logger(), " heading error (%.2f)", heading_error);
        // Just rotate in place until facing target
        out.twist.linear.x = 0.0;
        out.twist.angular.z = 1.0 * std::fabs(heading_error);
      } else if (std::fabs(heading_error) > 2) {
        //RCLCPP_INFO(get_logger(), " heading error (%.2f)", heading_error);
        // Just rotate in place until facing target
        out.twist.linear.x = 0.0;
        out.twist.angular.z = 0.8 * std::fabs(heading_error);
      } else */
        if (std::fabs(heading_error) > 0.1) {
        // Just rotate in place until facing target
        out.twist.linear.x = 0.0;//std::min(max_speed_, dist);
        out.twist.angular.z = 1.0 * std::fabs(heading_error);
      } else {
        // Drive forward with small angular correction
        out.twist.linear.x = std::min(max_speed_, dist);
        out.twist.angular.z = 0.5 * std::fabs(heading_error);
      }

      if (planner_delay_ms_ > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(planner_delay_ms_));
      }
      pubs_[name]->publish(out);
    }
  }



  int num_turtles_, planner_delay_ms_, target_period_ms_;
  double max_speed_;
  std::unordered_map<std::string, turtlesim::msg::Pose> poses_;
  std::unordered_map<std::string, geometry_msgs::msg::PointStamped> targets_;
  std::unordered_map<std::string, rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr> pubs_;
  std::vector<rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr> pose_subs_;
  std::vector<rclcpp::Subscription<geometry_msgs::msg::PointStamped>::SharedPtr> target_subs_;
  rclcpp::TimerBase::SharedPtr timer_;
  double TAU;
};

int main(int argc, char** argv){
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<PathPlannerNode>());
  rclcpp::shutdown();
  return 0;
}
