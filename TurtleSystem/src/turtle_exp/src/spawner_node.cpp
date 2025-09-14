// src/spawner_node.cpp
#include <rclcpp/rclcpp.hpp>
#include <turtlesim/srv/spawn.hpp>
#include <cstdlib>
#include <chrono>
#include <random>

using namespace std::chrono_literals;

class SpawnerNode : public rclcpp::Node {
public:
  SpawnerNode() : Node("spawner_node") {
    num_turtles_ = declare_parameter<int>("num_turtles", 3);
    x_min_ = declare_parameter<double>("x_min", 1.0);
    x_max_ = declare_parameter<double>("x_max", 10.0);
    y_min_ = declare_parameter<double>("y_min", 1.0);
    y_max_ = declare_parameter<double>("y_max", 10.0);

    client_ = create_client<turtlesim::srv::Spawn>("/spawn");
    while (!client_->wait_for_service(1s) && rclcpp::ok()) {
      RCLCPP_INFO(get_logger(), "Waiting for /spawn service...");
    }

    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> uni_x(x_min_, x_max_), uni_y(y_min_, y_max_);

    int turtles_pos_x[5] = {5, 1, 1, 10, 10};
    int turtles_pos_y[5] = {5, 1, 10, 1, 10};
    for (int i = 2; i <= num_turtles_; ++i) {
      auto req = std::make_shared<turtlesim::srv::Spawn::Request>();
      //req->x = uni_x(rng);
      //req->y = uni_y(rng);
      req->x = turtles_pos_x[i-1];
      req->y = turtles_pos_y[i-1];
      req->theta = 0.0;
      req->name = "turtle" + std::to_string(i);
      using ServiceResponseFuture =
            rclcpp::Client<turtlesim::srv::Spawn>::SharedFuture;
      auto callback = [this](ServiceResponseFuture future) {
            try {
                auto response = future.get();
                RCLCPP_INFO(this->get_logger(), "Spawned turtle: %s",
                            response->name.c_str());
            } catch (const std::exception &e) {
                RCLCPP_ERROR(this->get_logger(), "Spawn failed: %s", e.what());
            }
      };
      client_->async_send_request(req, callback);
    }
}
private:
  rclcpp::Client<turtlesim::srv::Spawn>::SharedPtr client_;
  int num_turtles_;
  double x_min_, x_max_, y_min_, y_max_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SpawnerNode>());
  rclcpp::shutdown();
  return 0;
}
