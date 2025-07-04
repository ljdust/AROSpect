#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "your_package_name/msg/counter_msg.hpp"
#include "your_package_name/msg/stamped_id.hpp"

using namespace std::chrono_literals;
using your_package_name::msg::CounterMsg;
using your_package_name::msg::StampedId;

class SensorNode : public rclcpp::Node
{
public:
    SensorNode()
    : Node("sensor_node"), counter_(0)
    {
        this->declare_parameter<std::string>("topic_name", "sensor_1/data");
        this->declare_parameter<double>("timer_frequency", 1.0);
        this->declare_parameter<double>("execution_delay", 0.0);
        this-> declare_parameter<int>("sensor_id",0);

        topic_name_ = this->get_parameter("topic_name").as_string();
        execution_delay_ = this->get_parameter("execution_delay").as_double();
        double frequency = this->get_parameter("timer_frequency").as_double();
        sensor_id_ = this->get_parameter("sensor_id").as_int();

        publisher_ = this->create_publisher<CounterMsg>(topic_name_, 10);
        auto period = std::chrono::duration<double>(frequency);
        timer_ = this->create_wall_timer(period, std::bind(&SensorNode::timer_callback, this));
    }

private:
    void timer_callback()
    {
        auto timestamp = this->now();

        CounterMsg msg = CounterMsg();
        StampedId entry;
        entry.stamp = timestamp;
        entry.id = sensor_id_;
        entry.counter = counter_++;
        msg.stamped_ids[0]=entry;
        msg.counter=1;

        std::this_thread::sleep_for(std::chrono::duration<double>(execution_delay_));

        publisher_->publish(msg);
    }

    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<CounterMsg>::SharedPtr publisher_;
    std::string topic_name_;
    double execution_delay_;
    int64_t counter_;
    int sensor_id_;
};
int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<SensorNode>());
    rclcpp::shutdown();
    return 0;
}
