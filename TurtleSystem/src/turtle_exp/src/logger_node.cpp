// src/logger_node.cpp
#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <std_msgs/msg/u_int32.hpp>
#include <unordered_map>
#include <fstream>
#include <string>

class LoggerNode : public rclcpp::Node {
public:
  LoggerNode() : Node("logger_node") {
    num_turtles_ = declare_parameter<int>("num_turtles", 3);
    csv_path_ = declare_parameter<std::string>("csv_path", "turtle_log.csv");

    file_.open(csv_path_, std::ios::out | std::ios::trunc);
    file_ << "turtle, target_stamp_ns, cmd_out_stamp_ns, e2e_ms, collisions\n";

    coll_sub_ = create_subscription<std_msgs::msg::UInt32>(
      "/collisions", 10,
      [this](std_msgs::msg::UInt32::SharedPtr c){ collisions_ = c->data; });

    for (int i = 1; i <= num_turtles_; ++i) {
      std::string name = "turtle" + std::to_string(i);

      auto sub_tgt = create_subscription<geometry_msgs::msg::PointStamped>(
        "/" + name + "/target", 10,
        [this, name](geometry_msgs::msg::PointStamped::SharedPtr t){
          targets_[name] = *t;
        });

      auto sub_cmd = create_subscription<geometry_msgs::msg::TwistStamped>(
        "/" + name + "/cmd_vel_out", 10,
        [this, name](geometry_msgs::msg::TwistStamped::SharedPtr c){
          uint64_t t_ns = 0;
          if (targets_.count(name)) {
            t_ns = rclcpp::Time(targets_[name].header.stamp).nanoseconds();
          }
          uint64_t c_ns = rclcpp::Time(c->header.stamp).nanoseconds();
          double e2e_ms = (t_ns == 0) ? -1.0 : (double)( (int64_t)c_ns - (int64_t)t_ns ) / 1.0e6;
          file_ << name << "," << t_ns << "," << c_ns << "," << e2e_ms << "," << collisions_ << "\n";
          file_.flush();
        });

      tgt_subs_.push_back(sub_tgt);
      cmd_subs_.push_back(sub_cmd);
    }
    RCLCPP_INFO(get_logger(), "Logging to: %s", csv_path_.c_str());
  }

  ~LoggerNode(){ if (file_.is_open()) file_.close(); }

private:
  int num_turtles_;
  std::string csv_path_;
  std::ofstream file_;
  std::unordered_map<std::string, geometry_msgs::msg::PointStamped> targets_;
  uint32_t collisions_{0};

  rclcpp::Subscription<std_msgs::msg::UInt32>::SharedPtr coll_sub_;
  std::vector<rclcpp::Subscription<geometry_msgs::msg::PointStamped>::SharedPtr> tgt_subs_;
  std::vector<rclcpp::Subscription<geometry_msgs::msg::TwistStamped>::SharedPtr> cmd_subs_;
};

int main(int argc, char** argv){
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<LoggerNode>());
  rclcpp::shutdown();
  return 0;
}
