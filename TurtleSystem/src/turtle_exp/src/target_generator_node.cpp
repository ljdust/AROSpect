// src/target_generator_node.cpp
#include <rclcpp/rclcpp.hpp>
#include <turtlesim/msg/pose.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <unordered_map>
#include <random>
#include <cmath>

class TargetGeneratorNode : public rclcpp::Node {
public:
  TargetGeneratorNode() : Node("target_generator") {
    num_turtles_ = declare_parameter<int>("num_turtles", 3);
    world_min_ = declare_parameter<double>("world_min", 0.5);
    world_max_ = declare_parameter<double>("world_max", 10.5);
    reach_thresh_ = declare_parameter<double>("reach_threshold", 0.5);
    target_period_ms_ = declare_parameter<int>("target_check_period_ms", 50);

    rng_.seed(std::random_device{}());
    dist_ = std::uniform_real_distribution<double>(world_min_, world_max_);
    //int target_pos_x[20] = {2, 3, 4, 5, 6, 7, 8, 9, 8, 7, 6, 5, 4, 3, 2, 3, 4, 5, 6, 7};
    //int target_pos_y[20] = {8, 7, 6, 5, 4, 3, 2, 8, 7, 6, 5, 4, 3, 2, 2, 3, 4, 8, 6, 7};
    cnt = 0;
    next_id = 0;

    for (int i = 1; i <= num_turtles_; ++i) {
      std::string name = "turtle" + std::to_string(i);
      auto sub = create_subscription<turtlesim::msg::Pose>(
          "/" + name + "/pose", 10,
          [this, name](const turtlesim::msg::Pose::SharedPtr p){ poses_[name] = *p; });

      auto pub = create_publisher<geometry_msgs::msg::PointStamped>("/" + name + "/target", 10);

      subs_.push_back(sub);
      pubs_[name] = pub;
      name_to_id_[name]= next_id;
      next_id++;
      randomize_target(name);  // initial target
    }

    timer_ = create_wall_timer(
      std::chrono::milliseconds(target_period_ms_),
      [this]() { this->tick(); });
  }

private:
  void randomize_target(const std::string& name) {
    //int target_pos_x[20] = {2, 8, 8, 8, 8, 2, 8, 9, 8, 7, 6, 5, 4, 3, 2, 3, 4, 5, 6, 7};
    //int target_pos_y[20] = {2, 8, 2, 8, 2, 2, 8, 8, 7, 6, 5, 4, 3, 2, 2, 3, 4, 8, 6, 7};
    int tarx[3][2] = {{5, 5},{10, 1},{10, 1}};
    int tary[3][2] = {{0, 11},{1, 1},{10, 10}};

    geometry_msgs::msg::PointStamped msg;
    msg.header.stamp = now();
    msg.header.frame_id = "map";
    //msg.point.x = dist_(rng_);
    //msg.point.y = dist_(rng_);
    //msg.point.x = target_pos_x[cnt];
    //msg.point.y = target_pos_y[cnt];
    msg.point.x = tarx[name_to_id_[name]][cnt2[name_to_id_[name]]];
    msg.point.y = tary[name_to_id_[name]][cnt2[name_to_id_[name]]];
    cnt2[name_to_id_[name]]++;
    if (cnt2[name_to_id_[name]]>1)
      cnt2[name_to_id_[name]]=0;

    cnt++;
    if (cnt > 5)
      cnt = 0;
    targets_[name] = msg;
    pubs_[name]->publish(msg);
    RCLCPP_INFO(get_logger(), "[%s] new target (%.2f, %.2f)", name.c_str(), msg.point.x, msg.point.y);
  }

  void tick() {
    for (auto& kv : poses_) {
      const auto& name = kv.first;
      const auto& pose = kv.second;
      const auto& tgt = targets_[name];
      double dx = tgt.point.x - pose.x;
      double dy = tgt.point.y - pose.y;
      if (std::hypot(dx, dy) <= reach_thresh_) {
        randomize_target(name);
      }
    }
  }

  int num_turtles_, target_period_ms_;
  double world_min_, world_max_, reach_thresh_;
  std::unordered_map<std::string, turtlesim::msg::Pose> poses_;
  std::unordered_map<std::string, geometry_msgs::msg::PointStamped> targets_;
  std::unordered_map<std::string, rclcpp::Publisher<geometry_msgs::msg::PointStamped>::SharedPtr> pubs_;
  std::vector<rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr> subs_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::mt19937 rng_;
  std::uniform_real_distribution<double> dist_;
  int cnt;
  int cnt2[3];
  std::unordered_map<std::string, int> name_to_id_;
  int next_id;
};

int main(int argc, char** argv){
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<TargetGeneratorNode>());
  rclcpp::shutdown();
  return 0;
}
