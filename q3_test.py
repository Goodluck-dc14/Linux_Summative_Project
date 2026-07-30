import sensor_analysis

data = [12.5, 18.0, 21.3, 16.7, 19.8, 22.1, 14.4]

print("Sample data:", data)
print("average:", sensor_analysis.average(data))
print("range_value:", sensor_analysis.range_value(data))
print("variance:", sensor_analysis.variance(data))
print("count_above(18.0):", sensor_analysis.count_above(data, 18.0))
print("statistics:", sensor_analysis.statistics(data))

try:
    sensor_analysis.average([])
except ValueError as exc:
    print("Empty dataset error:", exc)

try:
    sensor_analysis.average("not-a-list")
except TypeError as exc:
    print("Invalid type error:", exc)

try:
    sensor_analysis.average([1, 2, "x"])
except TypeError as exc:
    print("Non-numeric error:", exc)
