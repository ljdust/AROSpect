
# AROSpect – A ROS 2 Timing Introspection Framework

## 1. Overview

**AROSpect** is a modular framework for timing introspection in ROS 2 systems. It enables users to model message-passing architectures using standard node templates (Sensor, Filter, Fusion, Actuator) and perform detailed timing analysis in a controlled, reproducible setup.

![Overview](readme/overview.png)

- **ROS 2 Distribution:** Jazzy
- **Key Features:**
  - Parameterized nodes with synthetic delays
  - Custom message types for tracking
  - Logging and visual analysis tools

---

## 2. Repository Structure

```
├── src/
│   ├── CMakeLists.txt
│   ├── Package.xml
│   ├── config/
│   │   ├── autoware.yaml
│   │   └── config.yaml
│   ├── launch/
│   │   ├── launch_autoware.py
│   │   └── launch_sensor_experiment.py
│   ├── msg/
│   │   ├── CounterMsg.msg
│   │   └── StampedId.msg
│   └── nodes/
├── analysis/
│   ├── log/
│   │   └── log.csv
│   └── analysis.py
├── tracegraph/
│   └── traceconv.py
├── Readme/
│   ├── overview.pdf
│   ├── sensor.pdf
│   ├── filter.pdf
│   ├── fusion.pdf
│   ├── actuator.pdf
│   ├── plot.pdf
│   ├── overview.png
│   ├── sensor.png
│   ├── filter.png
│   ├── fusion.png
│   ├── actuator.png
│   ├── plot.png
│   └── plot_extended.png
├── README.md
```

---

## 3. Framework Architecture

### Node Types

AROSpect supports four primary node types:

- **Sensor** – Time-triggered data generation nodes.
- **Filter** – One or multiple input transformation nodes.
- **Fusion** – Subscription or timer-based message fusion nodes.
- **Actuator** – Terminal logging and analysis nodes.

### Custom Message Types

- `CounterMsg.msg`: Contains an array of `StampedId` messages and a `counter`.
- `StampedId.msg`: Includes `stamp`, `id`, and `counter` fields to uniquely track messages across the system.

All nodes in the system send the same type of message (CounterMsg), which is an array of stamped_ids with a fixed size (100) and a counter. The message initialisation can be found at src/msg/CounterMsg.msg. The counter indicates how many timestamps are in the current message.  The stamped_ids are a custom message type containing a timestamp, an id and a counter. The timestamp is a timestamp recorded in a node. The id is used to identify a sensor or a fusion node. The counter contains the information at what instance of execution of a specific sensor or fusion callback the message has been created.

---

## 4. Node Templates & Configuration

### 4.1 Sensor Node
A sensor is a node that contains a time triggered callback at the beginning of a processing chain.
The source code for the sensor template can be found at [sensor.cpp](src/nodes/sensor.cpp)


- **Architecture**
  
  ![Sensor Architecture](readme/sensor.png)

- **Behavior**: Emits time-stamped messages on a configurable timer.

Execution:
1. Take timestamp
2. Create Message
3. Execution Delay
4. Send Message to Topic

#### Parameters
The sensor callback requires four parameters to be set.
1. Topic_name: name of the topic the sensor publishes its data
2. timer_period_s: period in seconds
3. execution_delay_ms: minimum time in ms the execution should delay the sending of the message
4. sensor_id: a unique id from 0 to 100 in 10 increments. E.g. 0, 10, 20.

#### Yaml Configuration
```yaml
example_sensor:
  ros__parameters:
    topic_name: "sensor_data1"
    timer_period_ms: 2000.0
    execution_delay_ms: 50.0
    sensor_id: 10
```
#### Launch.py Configuration
```python
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os

def generate_launch_description():
    config_path = os.path.join(
        os.getenv('AMENT_PREFIX_PATH').split(':')[0],
        'share', 'your_package_name', 'config', 'config.yaml'
    )

    return LaunchDescription([
	Node(
            package='your_package_name',
            executable='sensor', #TODO: change to fusion node in the code
            name='example_sensor',
            parameters=[config_path]
        )
    ])
```
---

### 4.2 Filter Node

A node that receives a message, processes the message, publishing the result in a following topic.
The source code for the sensor template can be found at [sensor.cpp](src/nodes/filter.cpp)

- **Architecture**
  
  ![Filter Architecture](readme/filter.png)

- **Behavior**: Processes incoming messages and republishes them.

Two different filter callbacks can publish to the same topic.
1. Take timestamp
2. Create Message
3. Execution Delay
4. Send Message to Topic

#### Parameters

1.    num_subscriptions: amount of subscriptions the filter should have.
2.    subscription_topics: a list of topics the filter should subscribe to.
3.    output_topics: a list of topics the filter should publish to. Note that the publishers will be initialised in the subscription callbacks according to the order of declaration. 
4.    execution_delays_ms: delay in ms for each subscription callback. The order follows the order as the subscriptions are initialised.
5.    enable_timer: true or false, enables a timer to block the execution periodically
6.    timer_period_ms: 0.1 #TODO: change to period Period in seconds of the blocking timer
7.    timer_execution_delay_ms: 0.1 minimum time in seconds the timer should execute

#### Yaml Configuration
```yaml
filter:
  ros__parameters:
    num_subscriptions: 2
    subscription_topics: ["sensor_data1", "sensor_data2"]
    output_topics: ["filtered_data1", "filtered_data1"]
    execution_delays_ms: [500.0, 500.0]
    enable_timer: true
    timer_period_ms: 100.0
    timer_execution_delay_ms: 100.0
```

#### Launch.py
```python
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os

def generate_launch_description():
    config_path = os.path.join(
        os.getenv('AMENT_PREFIX_PATH').split(':')[0],
        'share', 'your_package_name', 'config', 'config.yaml'
    )

    return LaunchDescription([
	Node(
            package='your_package_name',
            executable='filter_node',
            name='example_filter',
            parameters=[config_path]
        )
    ])
```
---

### 4.3 Fusion Node

A fusion node receives messages from different topics and fuses them into one output message.
The source code for the sensor template can be found at [fusion.cpp](src/nodes/fusion.cpp)

- **Architecture**
  
  ![Fusion Architecture](readme/fusion.png)

There are different implementations of a fusion node possible. A subscription fusion fuses messages through a subscription callback. A timer fusion fuses messages in a timer callback.
Blocking can be used as well.

- **Behavior**: Fuses multiple inputs using subscription or timer callbacks.

#### Parameters

1.    mode: sub or tim (subscription or timer fusion)
    fusion_id: unique id in 10 increments, >=100
    num_subscriptions: number of subscriptions 
    subscription_topics: topic names of subscriptions
    fusion_output_callback: Only for subscription fusion, Value (idx, 0 -> x), identifying the callback from subscription topics
    fusion_output_topic: topic name of the output topic
    fusion_timer_period_ms: 1.0  period in milliseconds only for timer fusion callback
    execution_delay_ms: 0.1 execution delay in milliseconds in the callbacks #TODO: make unique for each callback
    enable_timer: true or false: blocking timer callback
    distraction_timer_period_ms: period in ms for the blocking timer #TODO: change name to period
    distraction_timer_execution_delay_ms: execution delay in ms for the blocking timer

#### Yaml Configuration
```yaml
fusion:
  ros__parameters:
    mode: "tim"
    fusion_id: 100
    num_subscriptions: 2
    subscription_topics: ["filtered_data1", "filtered_data2"]
    fusion_output_callback: 0
    fusion_output_topic: "fused_data"
    fusion_timer_period_ms: 1000.0
    execution_delay_ms: 100.0
    enable_timer: true
    distraction_timer_period_ms: 100.0
    distraction_timer_execution_delay_ms: 200.0
```

#### Launch.py
```python
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os

def generate_launch_description():
    config_path = os.path.join(
        os.getenv('AMENT_PREFIX_PATH').split(':')[0],
        'share', 'your_package_name', 'config', 'config.yaml'
    )

    return LaunchDescription([
	Node(
            package='your_package_name',
            executable='fusion_node',
            name='example_fusion',
            parameters=[config_path]
        )
    ])
```

---

### 4.4 Actuator Node

The actuator receives a message and acts as a sink for the processing chain. In the framework, the actuator prints the message with its timestamps to a csv bag for analysis and logging. The source code for the sensor template can be found at [actuator.cpp](src/nodes/actuator.cpp)

- **Architecture**
  
  ![Actuator Architecture](readme/actuator.png)

- **Behavior**: Receives final fused messages, logs to CSV.

Execution order:        
	1. Takes timestamp
        2. Delay
        3. Takes timestamp
        4. Writes to CSV

#### Parameters
1.2 Parameters and Initialisation
1.    input_topic: input topic name
2.    execution_delay_ms: execution delay in milliseconds
3.    enable_timer: true or false for blocking timer
4.    timer_period_ms: period in seconds for blocking timer
5.    timer_execution_delay_ms: delay in milliseconds
6.    csv_file_path: file path to the csv log file

#### YAML Config
```yaml
actuator:
  ros__parameters:
    input_topic: "fused_data"
    execution_delay_ms: 30.0
    enable_timer: true
    timer_period_ms: 100.0
    timer_execution_delay_ms: 100.0
    csv_file_path: "/your/path/to/analysis/log/log.csv"
```

#### Launch.py
```python
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
import os

def generate_launch_description():
    config_path = os.path.join(
        os.getenv('AMENT_PREFIX_PATH').split(':')[0],
        'share', 'your_package_name', 'config', 'config.yaml'
    )

    return LaunchDescription([
	Node(
            package='your_package_name',
            executable='actuator_node',
            name='example_actuator',
            parameters=[config_path]
        )
    ])
```

---

## 5. Running the Framework

Set the logging path in config.yaml -> actuator node

### Setup
```bash
source /opt/ros/jazzy/setup.bash
colcon build
source install/setup.bash
```

### Launch
```bash
ros2 launch your_package_name launch_sensor_experiment.py
ros2 launch your_package_name launch_autoware.py
```

### Analyze
Change the path to the log file
```bash
python3 analysis/analysis.py
```

---

## 6. Analysis & Visualization

The `analysis.py` script generates aligned plots of timing propagation across nodes. The example below illustrates how data from `sensor_1` is processed through different filters and fusion paths:

![Analysis Output](readme/plot_extended.png)

Subplots are aligned per actuator event, showing which sensor and processing path contributed to each final decision.

The pyton script analysis.py plots the time delays for each message from each sensor. Each sensor is shown in a different subplot. The plots are aligned, such that each column is one instance of a received message in the actuator and on what sensor readings the information is based. In fusion nodes, sensor readings from the same sensor can take different paths, hence there might be multiple instances of the same sensor. The different instances are shown through incremented ids. E.g. 21 and 20 are readings from the same sensor, but taken a different path in the fusion node (callback 0 and callback 1).

The following image
readme/plot.pdf is an analysis output of running the system shown in the overview. Sensor Data of sensor 1 can take paths through filter 1 and filter 2 before they get fused. Hence the fusion result can be based solely on filter 1 or filter 1 and filter 2. In the analysis, the subplot 11 is for messages from sensor 1 traveling through filter 2 before getting fused and subplot 10 is for messages from sensor 1 traveling through filter 1 before getting fused.


---

## 7. Workflow:
1. Run real system with ROS 2 tracing enabled
2. Convert trace with trace_analysis
3. Run graph analysis script to extract architecture
4. Configure system in launch.py and config.yaml
5. Run modeled system
6. Run analysis script

## 8. Future Work

- Model checking and verification of message flows
- Message payload modeling and compression effect studies
- Dynamic fault injection for robustness testing
- Timing injection for real hardware systems
- Parameter-based fuzz testing for edge behavior analysis

- Formal verification / model checking to capture all possible paths of the data in the experiments
- Appending Message types and frames to real systems to trace and analyse message passing
- Timing injection libraries for real ROS 2 systems
- Model the message size, reduce the size, how would that affect the latency
- Targeted Fuzzying through parameters, ranges of parameters instead of fixed values
- Triggering and Testing Failsafe functions!

---

## 9. Related Work

- [Teper et al. – E2E Latency Analysis in ROS 2](https://ieeexplore.ieee.org/document/9984789)

---

## 10. System Graph Analysis (Planned)

- Extract system architecture from ROS 2 traces
- Graph comparison between real and modeled system behavior
Currently empty: will add the python code to create graphviz graphs from ros2 tracing trace to analyse the system architecture.
Will contain a graphviz.pdf file for the autoware benchmark system as an example

![System Graph Example](tracegraph/autoware_graphviz.png)

