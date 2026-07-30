**Linux Programming Summative Project**

This repository contains solutions for all five summative project questions.

| Question | Files | Description |
|----------|-------|-------------|
| Q1 | `q1.c`, `program` | ELF investigation C program (stripped executable) |
| Q2 | `q2.asm`, `sensor_readings.txt` | x86-64 assembly text-file analysis |
| Q3 | `q3_sensor_analysis.c`, `setup.py`, `q3_test.py` | Python C extension `sensor_analysis` |
| Q4 | `q4.c` | Multithreaded producer-consumer order system |
| Q5 | `q5_server.c`, `q5_client.c` | TCP equipment booking client-server |

Environment: Linux (or WSL) with `gcc`, `binutils` (`as`, `ld`, `readelf`, `objdump`, `strip`), `python3`, `python3-dev`, `strace`, and `gdb`.

---

**Q1 — Investigating an ELF Executable**

**Compile and strip**

```bash
gcc -Wall -O0 -fno-inline -o program q1.c
strip program
```

### Run

```bash
./program
```

### Expected output

```
Sensor batch summary
Readings processed: 5
Total: 275
Above threshold (50): 3
```

### Inputs

No user input. The program uses fixed sample readings `{42, 67, 55, 31, 80}` and global threshold `50`.

### Useful analysis commands

```bash
readelf -h program
readelf -S program
readelf -d program
objdump -d program
strace ./program
gdb ./program
```

For easier GDB symbol names during debugging, also build an unstripped copy:

```bash
gcc -Wall -O0 -fno-inline -o program_debug q1.c
gdb ./program_debug
```

Example GDB session:

```
(gdb) break _start
(gdb) break main
(gdb) break compute_sum
(gdb) run
(gdb) backtrace
(gdb) print g_threshold
(gdb) print readings
(gdb) x/5d readings
(gdb) print count
```

---

**Q2 — Assembly-Based Text File Analysis**

**Build (GNU Assembler)**

```bash
as --64 -o q2.o q2.asm
ld -o q2 q2.o
```

### Input file

Place `sensor_readings.txt` in the same directory as the executable. One measurement per line. Empty lines count as missing measurements.

### Run

```bash
./q2
```

### Expected output (with provided sample file)

```
Total records: 8
Valid records: 6
```

### Error cases

- Missing/unreadable file: `Error: cannot open sensor_readings.txt`
- Read failure: `Error: failed to read file`

Handles both Unix (`\n`) and Windows (`\r\n`) line endings.

---

**Q3 — Python C Extension (`sensor_analysis`)**

### Build

```bash
python3 setup.py build_ext --inplace
```

### Run tests

```bash
python3 q3_test.py
```

### Expected behaviour

- `average(data)` → arithmetic mean
- `range_value(data)` → max − min
- `variance(data)` → sample variance
- `count_above(data, limit)` → count of values `>` limit
- `statistics(data)` → dict with `samples`, `average`, `minimum`, `maximum`
- Empty list / wrong type / non-numeric values raise Python exceptions

### Example interactive usage

```python
import sensor_analysis
data = [12.5, 18.0, 21.3, 16.7, 19.8, 22.1, 14.4]
print(sensor_analysis.average(data))
print(sensor_analysis.statistics(data))
```

---

**Q4 — Multithreaded Order Processing**

### Compile

```bash
gcc -Wall -O2 -pthread -o q4 q4.c
```

### Run

```bash
./q4
```

### Behaviour

- Kitchen (producer): prepares an order every 2 seconds, queue capacity 5
- Delivery (consumer): delivers an order every 4 seconds
- Monitor: prints status every 5 seconds
- Processes 20 orders then exits

### Expected output pattern

```
Order processing system started (queue capacity = 5, total orders = 20)
[Kitchen] Prepared order 1 | Queue size: 1
[Delivery] Starting delivery for order 1 | Queue size: 0
[Monitor] Orders prepared: X | Orders delivered: Y | Current Queue size: Z
[Kitchen] Queue full. Waiting...
[Delivery] Queue empty. Waiting...
All orders processed. System shutting down.
```

Full run takes roughly 80+ seconds because delivery is slower than preparation.

---

**Q5 — TCP Client–Server Equipment Booking**

### Compile

```bash
gcc -Wall -O2 -pthread -o q5_server q5_server.c
gcc -Wall -O2 -o q5_client q5_client.c
```

### Run server

```bash
./q5_server
```

Server listens on TCP port `5050`.

### Run client (another terminal)

```bash
./q5_client
# or
./q5_client 127.0.0.1
```

### Valid users

`STU001`, `STU002`, `RES001`, `RES002`, `LABADMIN`

### Client flow

1. Enter user ID
2. On success, view equipment list
3. Enter item number `1`–`5`
4. Receive reservation result
5. Session closes with `Session closed. Goodbye, USER_ID`

### Example sessions

Failed auth:

```
Enter user ID:
BADUSER
AUTH_FAIL: Unauthorized user
```

Successful reservation:

```
Enter user ID:
STU001
AUTH_OK: Authentication successful
Available equipment:
1. Microscope-A (available)
...
Select item number to reserve:
1
RESERVE_OK: Microscope-A reserved successfully for STU001
Session closed. Goodbye, STU001
```

Conflict:

```
RESERVE_FAIL: Microscope-A is already reserved by STU001
```

Open at least five client terminals to demonstrate concurrent connections.

---

**checklist**

- [ ] `q1.c` and stripped `program`
- [ ] `q2.asm` (+ `sensor_readings.txt`)
- [ ] `q3_sensor_analysis.c`, `setup.py`, `q3_test.py`
- [ ] `q4.c` (+ sample output)
- [ ] `q5_server.c`, `q5_client.c` (+ demo logs)
- [ ] Comprehensive README (this file)

