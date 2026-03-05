#include "rclcpp/rclcpp.hpp"
#include "builtin_interfaces/msg/time.hpp"
#include "your_package_name/msg/counter_msg.hpp"
#include "your_package_name/msg/stamped_id.hpp"
#include "./utilities.hpp"



#include <chrono>
#include <vector>
#include <string>

using namespace std::chrono_literals;
using CounterMsg = your_package_name::msg::CounterMsg;
using your_package_name::msg::StampedId;

class FusionNode : public rclcpp::Node {
public:
    FusionNode() : Node("fusion") {
        // Declare and get parameters
        this->declare_parameter<std::string>("mode", "sub");
        this->declare_parameter<int>("num_subscriptions", 1);
        this->declare_parameter<std::vector<std::string>>("subscription_topics");
        this->declare_parameter<std::string>("fusion_output_topic", "/fusion/output");
        this->declare_parameter<double>("fusion_timer_period_ms", 1.0);
        this->declare_parameter<double>("execution_delay_ms", 0.1);
        this-> declare_parameter<int>("fusion_id",10);
        this-> declare_parameter<int>("fusion_output_callback",0);
        this->declare_parameter<bool>("enable_timer", false);
        this->declare_parameter<double>("distraction_timer_period_ms", 1.0);
        this->declare_parameter<double>("distraction_timer_execution_delay_ms", 0.0);

        std::string mode = this->get_parameter("mode").as_string();
        num_subs_ = this->get_parameter("num_subscriptions").as_int();
        auto topics = this->get_parameter("subscription_topics").as_string_array();
        std::string out_topic = this->get_parameter("fusion_output_topic").as_string();
        double exec_delay = this->get_parameter("execution_delay_ms").as_double();
        double timer_period = this->get_parameter("fusion_timer_period_ms").as_double();
        fusion_id_ = this->get_parameter("fusion_id").as_int();
        fusion_output_callback_ = this->get_parameter("fusion_output_callback").as_int();

        publisher_ = this->create_publisher<CounterMsg>(out_topic, 10);

        if (mode == "sub") {
            // Create multiple subscriptions
            for (int i = 0; i < num_subs_; ++i) {
                auto topic = topics[i];
                auto callback = [this, i, exec_delay](const CounterMsg::SharedPtr msg) {
                    RCLCPP_INFO(this->get_logger(), "Fusion received msg from Sensor %d with counter: %d",msg->stamped_ids[0].id, msg->stamped_ids[0].counter);

                    auto idx = msg->counter;
                    auto new_msg = CounterMsg(*msg);
                    auto new_entry = StampedId();
                    new_entry.stamp = this->now();
                    new_entry.counter = msg->stamped_ids[idx-1].counter;
                    new_entry.id = msg->stamped_ids[idx-1].id+i;
                    for(int n=0; n<idx; n++){
                        new_msg.stamped_ids[n].id+=i;
                    }
                    new_msg.stamped_ids[idx]=new_entry;
                    new_msg.counter = idx+1;
                    msg_bucket[i] = new_msg;

                    burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(exec_delay)));

                    RCLCPP_INFO(this->get_logger(), "Delayed callback %d executed.", i);


                    if (i == fusion_output_callback_) {


                        auto new_msg2 = CounterMsg(msg_bucket[0]);
                        auto element_cnt = msg_bucket[0].counter;
                        for (int idx2 = 1; idx2<num_subs_; idx2++){
                            for (int cnt = 0; cnt < msg_bucket[idx2].counter; cnt++){
                                new_msg2.stamped_ids[element_cnt]=msg_bucket[idx2].stamped_ids[cnt];
                                element_cnt++;
                            }
                        }

                        //Append with idx 10 here
                        auto new_entry2 = StampedId();
                        new_entry2.stamp = this->now();
                        new_entry2.counter = msg->stamped_ids[idx-1].counter;
                        new_entry2.id = fusion_id_;
                        new_msg2.stamped_ids[element_cnt]=new_entry2;
                        new_msg2.counter = element_cnt+1;

                        // Forward message on first subscription
                        publisher_->publish(new_msg2);
                        RCLCPP_INFO(this->get_logger(), "Forwarded message on publisher.");
                        }

            };
            subscriptions_.push_back(this->create_subscription<CounterMsg>(topic, 10, callback));
        }
        }
        else if(mode == "tim"){
            for (int i = 0; i < num_subs_; ++i) {
                auto topic = topics[i];
                auto callback = [this, i, exec_delay](const CounterMsg::SharedPtr msg) {
                    //RCLCPP_INFO(this->get_logger(), "Fusion received msg from Sensor %d with counter: %d",msg->stamped_ids[0].id, msg->stamped_ids[0].counter);

                    auto idx = msg->counter;
                    auto new_msg = CounterMsg(*msg);
                    auto new_entry = StampedId();
                    new_entry.stamp = this->now();
                    new_entry.counter = msg->stamped_ids[idx-1].counter;
                    new_entry.id = msg->stamped_ids[idx-1].id+i;
                    for(int n=0; n<idx; n++){
                        new_msg.stamped_ids[n].id+=i;
                    }
                    new_msg.stamped_ids[idx]=new_entry;
                    new_msg.counter = idx+1;
                    msg_bucket[i] = new_msg;
                    //RCLCPP_INFO(this->get_logger(), "Delayed callback %d start.", i);
                    burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(exec_delay)));

                    //RCLCPP_INFO(this->get_logger(), "Delayed callback %d executed.", i);
                };
                subscriptions_.push_back(this->create_subscription<CounterMsg>(topic, 10, callback));
            }
            auto period = std::chrono::duration<double, std::milli>(timer_period);
            fusion_timer_ = this->create_wall_timer(
                period,
                [this, exec_delay]() {
                    //try {
                    auto new_msg2 = CounterMsg(msg_bucket[0]);
                    auto element_cnt = msg_bucket[0].counter;
                    for (int idx2 = 1; idx2<num_subs_; idx2++){
                        for (int cnt = 0; cnt < msg_bucket[idx2].counter; cnt++){
                            new_msg2.stamped_ids[element_cnt]=msg_bucket[idx2].stamped_ids[cnt];
                            element_cnt++;
                        }
                    }

                    //Append with idx 10 here
                    auto new_entry2 = StampedId();
                    new_entry2.stamp = this->now();
                    new_entry2.counter = msg_bucket[0].counter;
                    new_entry2.id = fusion_id_;
                    new_msg2.stamped_ids[element_cnt]=new_entry2;
                    new_msg2.counter = element_cnt+1;
                    burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(exec_delay)));

                    // Forward message on first subscription
                    publisher_->publish(new_msg2);
                }
            );
         }

        if (this->get_parameter("enable_timer").as_bool()) {
            double freq = this->get_parameter("distraction_timer_period_ms").as_double();
            timer_execution_delay_ = this->get_parameter("distraction_timer_execution_delay_ms").as_double();
            auto period = std::chrono::duration<double, std::milli>(freq);
            timer_ = this->create_wall_timer(period, std::bind(&FusionNode::timer_callback, this));
        }
    }

private:
    rclcpp::Publisher<CounterMsg>::SharedPtr publisher_;
    std::vector<rclcpp::Subscription<CounterMsg>::SharedPtr> subscriptions_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::TimerBase::SharedPtr fusion_timer_;
    int64_t counter_ = 0;
    int fusion_id_;
    int fusion_output_callback_;
    double execution_delay_;
    double timer_execution_delay_;
    int num_subs_;
    CounterMsg msg_bucket[10];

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
};

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<FusionNode>());
    rclcpp::shutdown();
    return 0;
}

