import csv
from collections import defaultdict
import matplotlib.pyplot as plt
from collections import defaultdict
import matplotlib.pyplot as plt
from collections import defaultdict

def plot_stacked_sensor_segments(all_sensor_timestamps,duration,large_system):
    sensor_ids = sorted(set().union(*[set(m.keys()) for m in all_sensor_timestamps]))
    num_sensors = len(sensor_ids)

    fig, axs = plt.subplots(num_sensors, 1, figsize=(12, 2.5 * num_sensors), sharex=True)

    if num_sensors == 1:
        axs = [axs]

    for ax, sensor_id in zip(axs, sensor_ids):
        data = []                # Segment durations per measurement
        overall_durations = []   # Total duration per measurement
        iteration_ids = []       # msg_id per measurement

        for measurement in all_sensor_timestamps:
            ts_list = measurement.get(sensor_id)
            if ts_list and len(ts_list) >= 2:
                # Sort by timestamp
                ts_sorted = sorted(ts_list, key=lambda x: x[1])

                # Segment durations
                deltas = [ts_sorted[i + 1][1] - ts_sorted[i][1] for i in range(len(ts_sorted) - 1)]
                data.append(deltas)
                overall_durations.append(ts_sorted[-1][1] - ts_sorted[0][1])
                iteration_ids.append(str(ts_sorted[0][0]))  # msg_id from first timestamp
            else:
                data.append([])
                overall_durations.append(0)
                iteration_ids.append("")

        # Plot stacked bars
        bottoms = [0] * len(data)
        max_segments = max(len(d) for d in data)
        #OPTION WITHOUT LABELS IN SEGMENTS GOOD FOR LOTS OF DATA
        if large_system:
            for seg_i in range(max_segments):
                seg_values = [d[seg_i] if len(d) > seg_i else 0 for d in data]
                ax.bar(range(len(data)), seg_values, bottom=bottoms, label=f"Segment {seg_i}", width=0.6)
                bottoms = [b + v for b, v in zip(bottoms, seg_values)]
        else:
        #OPTION WITH LABELS IN SEGMENTS GOOD FOR LESS DATA
            for seg_i in range(max_segments):
                seg_values = [d[seg_i] if len(d) > seg_i else 0 for d in data]
                bars = ax.bar(range(len(data)), seg_values, bottom=bottoms, label=f"Segment {seg_i}", width=0.6)

                # Add labels on each segment
                for bar, value in zip(bars, seg_values):
                    if value > 0:
                        x = bar.get_x() + bar.get_width() / 2
                        y = bar.get_y() + bar.get_height() / 2
                        text = f"{value / 1_000_000:.1f} ms"
                        ax.text(x, y, text, ha='center', va='center', fontsize=7, color='black')

                # Update bottoms for next stacked level
                bottoms = [b + v for b, v in zip(bottoms, seg_values)]

        # Plot total duration overlay
        #ax.plot(range(len(overall_durations)), overall_durations,
        #        color='black', linestyle='', marker='', label='Total Duration')

        # Annotate msg_id above each bar
        #for i, (height, label) in enumerate(zip(overall_durations, iteration_ids)):
        #    ax.text(i, height + max(overall_durations) * 0.01,
        #           label, ha='center', va='bottom', fontsize=8, color='black')

        for i, (height, label, segments) in enumerate(zip(overall_durations, iteration_ids, data)):
            num_segments = len(segments)
            #max_segment = max(segments) if segments else 0
            max_segment = sum(segments) if segments else 0
            max_segment_ms = max_segment / 1_000_000
            if large_system:
                text = f"{label}\n{num_segments}"
            else:
                text = f"msg: {label}\n{max_segment_ms:.2f} ms\nseg: {num_segments}"
            ax.text(i, height + max(overall_durations) * 0.01,
                    text, ha='center', va='bottom', fontsize=8, color='black')
        ax.set_title(f"Sensor {sensor_id}")
        ax.set_ylabel("Time (ns)")
        #ax.grid(True)
        if not large_system:
            ax.legend(
            loc='upper center',
            bbox_to_anchor=(0.5, -0.15),
            ncol=10,
            frameon=False
            )
            ax.set_xlabel("Measurement Iteration")

    #axs[-1].set_xlabel("Measurement Iteration")
    plt.tight_layout()
    if not large_system:
        plt.subplots_adjust(hspace=0.6)
    plt.show()



def parse_measurement(row):
    num_timestamps = int(row[0])
    data = row[1:]
    timestamps = []

    for i in range(num_timestamps):
        base = i * 3
        component_id = int(data[base])
        msg_id = int(data[base + 1])
        ts = int(data[base + 2])
        timestamps.append((component_id, msg_id, ts))

    return timestamps

def process_csv(filename):
    all_sensor_durations = []
    all_sensor_timestamps = []
    all_sensor_timestamps_ids = []

    with open(filename, 'r') as csvfile:
        reader = csv.reader(csvfile)
        for row_index, row in enumerate(reader):
            timestamps = parse_measurement(row)
            sensor_timestamps = defaultdict(list)
            sensor_timestamps_ids = defaultdict(list)

            # Collect timestamps by sensor ID (IDs < 10)
            for component_id, msg_id, ts in timestamps:
                if component_id < 100:
                    sensor_timestamps[component_id].append(ts)
                    sensor_timestamps_ids[component_id].append((msg_id, ts))
                if component_id >=100:
                    # Append this timestamp to all existing sensor keys
                    for sid in sensor_timestamps:
                        sensor_timestamps[sid].append(ts)
                        sensor_timestamps_ids[sid].append((msg_id, ts))
            sensor_durations = {}

            # Compute duration (max - min) per sensor
            for sensor_id, ts_list in sensor_timestamps.items():
                min_ts = min(ts_list)
                #max_ts = max(ts_list)
                max_ts = max(ts for _, _, ts in timestamps)
                duration = max_ts - min_ts
                sensor_durations[sensor_id] = duration

            all_sensor_durations.append(sensor_durations)
            all_sensor_timestamps.append(sensor_timestamps)
            all_sensor_timestamps_ids.append(sensor_timestamps_ids)

    return all_sensor_durations, all_sensor_timestamps, all_sensor_timestamps_ids

if __name__ == "__main__":
    filename = "turtlesim_turtle1_SC_Revision.csv" # Replace with your actual CSV file path
    results, ts, tsid = process_csv(filename)
    plot_stacked_sensor_segments(tsid,results,True)
