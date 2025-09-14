// src/collision_monitor_node.cpp
#include <rclcpp/rclcpp.hpp>
#include <turtlesim/msg/pose.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_msgs/msg/u_int32.hpp>
#include <unordered_map>
#include <cmath>
#include <thread>
#include <chrono>

class CollisionMonitorNode : public rclcpp::Node {
public:
  CollisionMonitorNode() : Node("collision_monitor") {
    num_turtles_ = declare_parameter<int>("num_turtles", 3);
    safe_dist_ = declare_parameter<double>("safe_distance", 0.7);
    monitor_delay_ms_ = declare_parameter<int>("monitor_delay_ms", 0);
    min_scale_ = declare_parameter<double>("min_speed_scale", 0.2);
    target_period_ms_ = declare_parameter<int>("target_check_period_ms", 50);

    for (int i = 1; i <= num_turtles_; ++i) {
      std::string name = "turtle" + std::to_string(i);
      auto sub = create_subscription<turtlesim::msg::Pose>(
        "/" + name + "/pose", 10, [this, name](turtlesim::msg::Pose::SharedPtr p){ poses_[name] = *p; });
      subs_.push_back(sub);
      speed_scale_pubs_[name] = create_publisher<std_msgs::msg::Float32>("/" + name + "/speed_scale", 10);
    }
    coll_pub_ = create_publisher<std_msgs::msg::UInt32>("/collisions", 10);

    timer_ = create_wall_timer(
      std::chrono::milliseconds(target_period_ms_),
      [this](){ this->tick(); }
    );
  }

private:
  void tick() {
    if (monitor_delay_ms_ > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(monitor_delay_ms_));
    }
    // Default scales = 1.0
    std::unordered_map<std::string, float> scale;
    for (const auto& kv : poses_) scale[kv.first] = 1.0f;

    // Pairwise check
    std::vector<std::pair<std::string,std::string>> colliding_pairs;
    for (const auto& a : poses_) {
      for (const auto& b : poses_) {
        if (a.first >= b.first) continue;
        double dx = a.second.x - b.second.x;
        double dy = a.second.y - b.second.y;
        double d = std::hypot(dx, dy);
        if (d < safe_dist_) {
          //colliding_pairs.push_back({a.first, b.first});
          scale[a.first] = std::min(scale[a.first], (float)min_scale_);
          scale[b.first] = std::min(scale[b.first], (float)min_scale_);
        }
        if (d<1) {
          colliding_pairs.push_back({a.first, b.first});
        }
      }
    }

    // Publish scales
    for (const auto& kv : scale) {
      std_msgs::msg::Float32 s; s.data = kv.second;
      if(kv.first == "turtle1"){
          s.data = 1.0;
          speed_scale_pubs_[kv.first]->publish(s);
          }
      else
        speed_scale_pubs_[kv.first]->publish(s);
    }

    // Update collision count
    if (!colliding_pairs.empty()) {
      collision_count_ += (uint32_t)colliding_pairs.size();
      std_msgs::msg::UInt32 m; m.data = collision_count_;
      coll_pub_->publish(m);
      RCLCPP_WARN(get_logger(), "Collisions detected: +%zu (total=%u)", colliding_pairs.size(), collision_count_);
    }
  }

  int num_turtles_, monitor_delay_ms_, target_period_ms_;
  double safe_dist_, min_scale_;
  uint32_t collision_count_{0};
  std::unordered_map<std::string, turtlesim::msg::Pose> poses_;
  std::vector<rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr> subs_;
  std::unordered_map<std::string, rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr> speed_scale_pubs_;
  rclcpp::Publisher<std_msgs::msg::UInt32>::SharedPtr coll_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char** argv){
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<CollisionMonitorNode>());
  rclcpp::shutdown();
  return 0;
}
