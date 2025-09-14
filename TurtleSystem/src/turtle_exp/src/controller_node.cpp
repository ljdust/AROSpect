// src/controller_node.cpp
#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <std_msgs/msg/float32.hpp>
#include <unordered_map>
#include <thread>
#include <chrono>

class ControllerNode : public rclcpp::Node {
public:
  ControllerNode() : Node("controller") {
    num_turtles_ = declare_parameter<int>("num_turtles", 3);
    ctrl_delay_ms_ = declare_parameter<int>("controller_delay_ms", 0);
    target_period_ms_ = declare_parameter<int>("target_check_period_ms", 50);

    for (int i = 1; i <= num_turtles_; ++i) {
      const std::string name = "turtle" + std::to_string(i);

      auto sub_des = create_subscription<geometry_msgs::msg::TwistStamped>(
        "/" + name + "/cmd_vel_desired", 10,
        [this, name](geometry_msgs::msg::TwistStamped::SharedPtr t){ desired_[name] = *t; });

      auto sub_scale = create_subscription<std_msgs::msg::Float32>(
        "/" + name + "/speed_scale", 10,
        [this, name](std_msgs::msg::Float32::SharedPtr s){ scales_[name] = s->data; });

      auto pub_cmd = create_publisher<geometry_msgs::msg::TwistStamped>("/" + name + "/cmd_vel_out", 10);
      auto pub_raw = create_publisher<geometry_msgs::msg::Twist>("/" + name + "/cmd_vel", 10);

      des_subs_.push_back(sub_des);
      scale_subs_.push_back(sub_scale);
      pubs_out_[name] = pub_cmd;
      pubs_cmd_[name] = pub_raw;
    }

    timer_ = create_wall_timer(
      std::chrono::milliseconds(target_period_ms_),
      [this](){ this->step(); });
  }

private:
  void step() {
    for (auto& kv : desired_) {
      const auto& name = kv.first;
      auto tw = kv.second; // copy

      float scale = 1.0f;
      if (scales_.count(name)) scale = scales_[name];

      tw.twist.linear.x  *= scale;
      tw.twist.angular.z *= 1.0; // leave turning unchanged

      if (ctrl_delay_ms_ > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(ctrl_delay_ms_));
      }

      // Publish stamped for logging and raw Twist to turtlesim
      tw.header.stamp = now();
      pubs_out_[name]->publish(tw);

      geometry_msgs::msg::Twist cmd;
      cmd.linear.x = tw.twist.linear.x;
      cmd.angular.z = tw.twist.angular.z;
      pubs_cmd_[name]->publish(cmd);
    }
  }

  int num_turtles_, ctrl_delay_ms_, target_period_ms_;
  std::unordered_map<std::string, geometry_msgs::msg::TwistStamped> desired_;
  std::unordered_map<std::string, float> scales_;
  std::unordered_map<std::string, rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr> pubs_out_;
  std::unordered_map<std::string, rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr> pubs_cmd_;
  std::vector<rclcpp::Subscription<geometry_msgs::msg::TwistStamped>::SharedPtr> des_subs_;
  std::vector<rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr> scale_subs_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char** argv){
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ControllerNode>());
  rclcpp::shutdown();
  return 0;
}
