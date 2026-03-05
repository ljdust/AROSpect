#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "your_package_name/msg/counter_msg.hpp"
#include "your_package_name/msg/stamped_id.hpp"
#include "./utilities.hpp"


using namespace std::chrono_literals;
using your_package_name::msg::CounterMsg;
using your_package_name::msg::StampedId;

class FilterNode : public rclcpp::Node
{
public:
    FilterNode()
    : Node("filter_node")
    {
        this->declare_parameter<std::string>("input_topic", "sensor_1/data");
        this->declare_parameter<std::string>("output_topic", "filtered/data");
        this->declare_parameter<std::vector<double>>("execution_delays_ms");
        this->declare_parameter<bool>("enable_timer", false);
        this->declare_parameter<double>("timer_period_ms", 1.0);
        this->declare_parameter<double>("timer_execution_delay_ms", 0.0);
        this->declare_parameter<int>("num_subscriptions", 1);
        this->declare_parameter<std::vector<std::string>>("subscription_topics");
        this->declare_parameter<std::vector<std::string>>("output_topics");

        input_topic_ = this->get_parameter("input_topic").as_string();
        output_topic_ = this->get_parameter("output_topic").as_string();
        execution_delays_ = this->get_parameter("execution_delays_ms").as_double_array();
        num_subs_ = this->get_parameter("num_subscriptions").as_int();
        auto input_topics = this->get_parameter("subscription_topics").as_string_array();
        auto output_topics = this->get_parameter("output_topics").as_string_array();

        std::unordered_map<std::string, rclcpp::Publisher<CounterMsg>::SharedPtr> publisher_map;

        for (int i = 0; i < num_subs_; ++i) {
            auto input_topic = input_topics[i];
            auto output_topic = output_topics[i];
            auto delay = execution_delays_[i];

            // Only create a publisher if this topic hasn’t been used yet
            if (publisher_map.find(output_topic) == publisher_map.end()) {
                auto pub = this->create_publisher<CounterMsg>(output_topic, 10);
                publisher_map[output_topic] = pub;
            }

            // Store the publisher index for use in callback
            auto pub = publisher_map[output_topic];
            publishers_.push_back(pub);  // optional: only if you want to keep a list

            auto callback = [this, i, delay, pub](const CounterMsg::SharedPtr msg) {
                auto idx = msg->counter;
                auto new_msg = CounterMsg(*msg);
                auto new_entry = StampedId();
                new_entry.stamp = this->now();
                new_entry.counter = msg->stamped_ids[idx - 1].counter;
                new_entry.id = msg->stamped_ids[idx - 1].id;
                new_msg.stamped_ids[idx] = new_entry;
                new_msg.counter = idx + 1;

                burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(delay)));
                pub->publish(new_msg);
            };

            subscriptions_.push_back(this->create_subscription<CounterMsg>(input_topic, 10, callback));
        }


        if (this->get_parameter("enable_timer").as_bool()) {
            double freq = this->get_parameter("timer_period_ms").as_double();
            timer_execution_delay_ = this->get_parameter("timer_execution_delay_ms").as_double();
            auto period = std::chrono::duration<double, std::milli>(freq);
            timer_ = this->create_wall_timer(period, std::bind(&FilterNode::timer_callback, this));
        }
    }

private:

    void timer_callback()
    {
        auto t0 = this->now();
        burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(timer_execution_delay_)));
        //RCLCPP_INFO(this->get_logger(), "Timer callback triggered at %.3f", t0.seconds());
    }

    void burn_cpu_cycles(std::chrono::nanoseconds duration)
    {
        if (duration > std::chrono::nanoseconds::zero()) {
        auto end_time = examples_rclcpp_cbg_executor::get_current_thread_time() + duration;
        int x = 0;
        bool do_again = true;
        while (do_again) {
        while (x != std::rand() && x % 1000 != 0) {
            x++;
        }
        do_again = (examples_rclcpp_cbg_executor::get_current_thread_time() < end_time);
        }
    }
    }

    std::vector<rclcpp::Subscription<CounterMsg>::SharedPtr> subscriptions_;
    std::vector<rclcpp::Publisher<CounterMsg>::SharedPtr> publishers_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::string input_topic_;
    std::string output_topic_;
    std::vector<double> execution_delays_;
    double timer_execution_delay_;
    int num_subs_;
};
int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<FilterNode>());
    rclcpp::shutdown();
    return 0;
}
