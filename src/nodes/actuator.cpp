#include "rclcpp/rclcpp.hpp"
#include "your_package_name/msg/counter_msg.hpp"
#include "your_package_name/msg/stamped_id.hpp"
#include "builtin_interfaces/msg/time.hpp"
#include "./utilities.hpp"

#include <fstream>
#include <chrono>
#include <string>


using std::placeholders::_1;
using namespace std::chrono_literals;
using CounterMsg = your_package_name::msg::CounterMsg;
using your_package_name::msg::StampedId;

class ActuatorNode : public rclcpp::Node {
public:
    ActuatorNode() : Node("actuator") {
        this->declare_parameter<std::string>("input_topic", "filtered");
        this->declare_parameter<double>("execution_delay_ms", 0.0);
        this->declare_parameter<std::string>("csv_file_path", "/tmp/timing_log.csv");
        this->declare_parameter<bool>("enable_timer", false);
        this->declare_parameter<double>("timer_period_ms", 1.0);
        this->declare_parameter<double>("timer_execution_delay_ms", 0.0);

        std::string input_topic = this->get_parameter("input_topic").as_string();
        execution_delay_ = this->get_parameter("execution_delay_ms").as_double();
        csv_file_path_ = this->get_parameter("csv_file_path").as_string();
        bool enable_timer = this->get_parameter("enable_timer").as_bool();
        timer_period_ = this->get_parameter("timer_period_ms").as_double();
        timer_execution_delay_ = this->get_parameter("timer_execution_delay_ms").as_double();

        sub_ = this->create_subscription<CounterMsg>(input_topic, 10, std::bind(&ActuatorNode::callback, this, _1));

        if (enable_timer) {
            timer_ = this->create_wall_timer(
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::duration<double, std::milli>(timer_period_)),
                std::bind(&ActuatorNode::timer_callback, this));
        }
    }

private:
    rclcpp::Subscription<CounterMsg>::SharedPtr sub_;
    rclcpp::Publisher<CounterMsg>::SharedPtr pub_;
    rclcpp::TimerBase::SharedPtr timer_;
    double execution_delay_;
    std::string csv_file_path_;
    double timer_period_;
    double timer_execution_delay_;

    builtin_interfaces::msg::Time to_builtin_msg(const rclcpp::Time & time) {
        builtin_interfaces::msg::Time t;
        t.sec = static_cast<int32_t>(time.seconds());
        t.nanosec = static_cast<uint32_t>(time.nanoseconds() % 1000000000);
        return t;
    }

    double time_to_double(const builtin_interfaces::msg::Time & t) {
        return static_cast<double>(t.sec) + static_cast<double>(t.nanosec) / 1e9;
    }

    void callback(const CounterMsg::SharedPtr msg) {
        rclcpp::Time pre_exec = this->now();

        //RCLCPP_INFO(this->get_logger(), "Actuator callback received chain from Sensor %d count: %d",msg->stamped_ids[0].id, msg->stamped_ids[0].counter);

        burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(execution_delay_)));

        rclcpp::Time post_exec = this->now();

        auto idx = msg->counter;
        CounterMsg forward_msg = *msg;
        auto new_entry = StampedId();
        new_entry.stamp = pre_exec;
        new_entry.counter = msg->stamped_ids[idx-1].counter;
        new_entry.id = msg->stamped_ids[idx-1].id;
        forward_msg.stamped_ids[idx]=new_entry;
        forward_msg.counter = idx+1;
        idx++;

        auto new_entry2 = StampedId();
        new_entry2.stamp = post_exec;
        new_entry2.counter = msg->stamped_ids[idx-2].counter;
        new_entry2.id = msg->stamped_ids[idx-2].id;
        forward_msg.stamped_ids[idx]=new_entry2;
        forward_msg.counter = idx+1;
        idx++;

        std::ofstream file(csv_file_path_, std::ios::app);
        if (file.is_open()) {
            file << forward_msg.counter;
            for (int i=0; i<idx; i++){
                file << "," << forward_msg.stamped_ids[i].id;
                file << "," << forward_msg.stamped_ids[i].counter;
                rclcpp::Time ts1 = rclcpp::Time(forward_msg.stamped_ids[i].stamp);
                rclcpp::Time ts2 = rclcpp::Time(forward_msg.stamped_ids[0].stamp);
                double ts = (ts1 - ts2).seconds();
                file <<","<< std::setw(9) << std::setfill('0') << ts1.nanoseconds();
            }
            file << std::endl;
            file.flush();
            file.close();
            RCLCPP_INFO(this->get_logger(), "Successfully wrote message");
        } else {
            RCLCPP_ERROR(this->get_logger(), "Failed to open CSV file at %s", csv_file_path_.c_str());
        }
    }

    void timer_callback() {
        rclcpp::Time now = this->now();
        //RCLCPP_INFO(this->get_logger(), "Actuator timer callback at %f", now.seconds());

        burn_cpu_cycles(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::duration<double, std::milli>(timer_execution_delay_)));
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

int main(int argc, char * argv[]) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ActuatorNode>());
    rclcpp::shutdown();
    return 0;
}
