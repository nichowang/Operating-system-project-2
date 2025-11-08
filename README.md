# Experimental Results

Test Setup:
The test program calls the prinfo system call (syscall number 181) using the syscall() function. Compiled everything with -static and ran it in QEMU.

Section 7 Experiments:

Experiment 1 - sleep() test:

```
root@OpenWrt:/mnt# ./exp1_s~1 &
root@OpenWrt:/mnt# SLEEP_PID=$!
root@OpenWrt:/mnt# echo "Sleep PID: $SLEEP_PID"
Sleep PID: 648
root@OpenWrt:/mnt# ./test $SLEEP_PID
PID: 648
Sleeping for 100 seconds...

===============================================
Process Information for PID: 648
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            648
Parent PID:            265
Older Sibling PID:     0
Younger Sibling PID:   649
Youngest Child PID:    0
Start Time:            97864905662
User Time:             0 jiffies
System Time:           13 jiffies
Children User Time:    0 jiffies
Children System Time:  0 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               exp1_s~1
Pending Signals:       0x0
Open File Descriptors: 3
===============================================
```

The process shows state 1 (INTERRUPTIBLE), which makes sense since it's blocked on sleep(). Process can still be woken up by signals.

Experiment 2 - calling prinfo() on itself:

```
root@OpenWrt:/mnt# ./exp2_s~1
My PID: 646
Calling prinfo on myself...
State: 0 (RUNNING)
Command: exp2_s~1
Parent PID: 265
root@OpenWrt:/mnt# ./exp2_s~1
My PID: 654
Calling prinfo on myself...
State: 0 (RUNNING)
Command: exp2_s~1
Parent PID: 265
root@OpenWrt:/mnt# ./exp2_s~1
My PID: 655
Calling prinfo on myself...
State: 0 (RUNNING)
Command: exp2_s~1
Parent PID: 265
root@OpenWrt:/mnt# ./exp2_s~1
My PID: 656
Calling prinfo on myself...
State: 0 (RUNNING)
Command: exp2_s~1
Parent PID: 265
```

Ran it a few times, always gets state 0 (RUNNING). That's expected since the process is actively running when it calls the system call.

Experiment 3 - blocking signals:

```
root@OpenWrt:/mnt# ./exp3_s~1
My PID: 647
Blocked SIGUSR2
Sending SIGUSR2 twice...
Pending signals: 0x800
```

Pending signals shows 0x800. SIGUSR2 is signal 12, so bit 11 is set (0x800 = 1 << 11). Even though I sent SIGUSR2 twice, only one shows up as pending. This is because Unix signals use a bitmask - each signal type gets one bit. If you send the same signal multiple times while it's already pending, the bit is already set to 1, so there's no way to tell if it was sent once or ten times. That's why signals don't queue.

Additional tests:

Testing basic functionality - checked state, UIDs, parent PID, and process name:

./test 1 debug
```
root@OpenWrt:/mnt# ./test 1 debug
[  214.447449] random: crng init done
[  214.450769] random: 80 urandom warning(s) missed due to ratelimiting

=== Structure Offset Debug Information ===
state offset:              0x0
pid offset:                0x8
parent_pid offset:         0xc
older_sibling_pid offset:  0x10
younger_sibling_pid offset:0x14
youngest_child_pid offset: 0x18
start_time offset:         0x20
user_time offset:          0x28
sys_time offset:           0x30
cutime offset:             0x38
cstime offset:             0x40
ruid offset:               0x48
euid offset:               0x50
suid offset:               0x58
comm offset:               0x60
signal offset:             0x70
num_open_fds offset:       0x78
Total structure size:      0x80
=========================================

===============================================
Process Information for PID: 1
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            1
Parent PID:            0
Older Sibling PID:     0
Younger Sibling PID:   0
Youngest Child PID:    637
Start Time:            66101129
User Time:             25 jiffies
System Time:           460 jiffies
Children User Time:    348642017 jiffies
Children System Time:  233719497 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               procd
Pending Signals:       0x0
Open File Descriptors: 8
===============================================
```

./test $$ (shell process)
```
root@OpenWrt:/mnt# ./test $$
===============================================
Process Information for PID: 264
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            264
Parent PID:            1
Older Sibling PID:     263
Younger Sibling PID:   265
Youngest Child PID:    648
Start Time:            6203495406
User Time:             1 jiffies
System Time:           5 jiffies
Children User Time:    4634159 jiffies
Children System Time:  34166730 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               ash
Pending Signals:       0x0
Open File Descriptors: 4
===============================================
```

Looks good - state is reported correctly (INTERRUPTIBLE for waiting processes), all three UIDs show 0 (root), parent PID is correct (0 for init, 1 for shell), and command names match ("procd" for init, "ash" for shell).

Testing sibling and child relationships:

./test $$
```
root@OpenWrt:/mnt# ./test $$
===============================================
Process Information for PID: 265
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            265
Parent PID:            1
Older Sibling PID:     264
Younger Sibling PID:   266
Youngest Child PID:    659
Start Time:            7268315879
User Time:             0 jiffies
System Time:           11 jiffies
Children User Time:    3303996 jiffies
Children System Time:  64111536 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               ash
Pending Signals:       0x0
Open File Descriptors: 4
===============================================
```

Process tree looks correct - older sibling is 264, younger is 266, youngest child is 659, parent is 1.

Testing pending signals:

Signal test on shell
```
root@OpenWrt:/mnt# echo "Testing signals on current shell (PID $$)"
Testing signals on current shell (PID 264)
root@OpenWrt:/mnt# ./test $$
===============================================
Process Information for PID: 264
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            264
Parent PID:            1
Older Sibling PID:     263
Younger Sibling PID:   265
Youngest Child PID:    660
Start Time:            6203495406
User Time:             2 jiffies
System Time:           22 jiffies
Children User Time:    6248574 jiffies
Children System Time:  51719760 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               ash
Pending Signals:       0x0
Open File Descriptors: 4
===============================================
```

Signal sent to running process
```
root@OpenWrt:/mnt# sleep 300 &
root@OpenWrt:/mnt# TEST_PID=$!
root@OpenWrt:/mnt# echo "Test PID: $TEST_PID"
Test PID: 648
root@OpenWrt:/mnt# ./test $TEST_PID
===============================================
Process Information for PID: 648
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            648
Parent PID:            264
Older Sibling PID:     647
Younger Sibling PID:   649
Youngest Child PID:    0
Start Time:            174478318757
User Time:             0 jiffies
System Time:           1 jiffies
Children User Time:    0 jiffies
Children System Time:  0 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               sleep
Pending Signals:       0x0
Open File Descriptors: 3
===============================================
root@OpenWrt:/mnt# kill -USR1 $TEST_PID
root@OpenWrt:/mnt# ./test $TEST_PID
prinfo syscall failed: Invalid argument
Error code: 22
Process with PID 648 does not exist or invalid argument
[2]+  User defined signal 1      sleep 300
```

Signals queued on stopped process
```
root@OpenWrt:/mnt# sleep 300 &
root@OpenWrt:/mnt# TEST_PID=$!
root@OpenWrt:/mnt# echo "PID: $TEST_PID"
PID: 652
root@OpenWrt:/mnt# kill -STOP $TEST_PID
root@OpenWrt:/mnt# ./test $TEST_PID
===============================================
Process Information for PID: 652
===============================================
State:                 260 (UNKNOWN)
Process ID:            652
Parent PID:            264
Older Sibling PID:     647
Younger Sibling PID:   653
Youngest Child PID:    0
Start Time:            279883783003
User Time:             1 jiffies
System Time:           0 jiffies
Children User Time:    0 jiffies
Children System Time:  0 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               sleep
Pending Signals:       0x0
Open File Descriptors: 3
===============================================
[2]+  Stopped (signal)           sleep 300
root@OpenWrt:/mnt# kill -USR1 $TEST_PID
root@OpenWrt:/mnt# ./test $TEST_PID
===============================================
Process Information for PID: 652
===============================================
State:                 260 (UNKNOWN)
Process ID:            652
Parent PID:            264
Older Sibling PID:     647
Younger Sibling PID:   654
Youngest Child PID:    0
Start Time:            279883783003
User Time:             1 jiffies
System Time:           0 jiffies
Children User Time:    0 jiffies
Children System Time:  0 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               sleep
Pending Signals:       0x200
Open File Descriptors: 3
===============================================
root@OpenWrt:/mnt# kill -USR2 $TEST_PID
[1]-  Done                       sleep 300
root@OpenWrt:/mnt# ./test $TEST_PID
===============================================
Process Information for PID: 652
===============================================
State:                 260 (UNKNOWN)
Process ID:            652
Parent PID:            264
Older Sibling PID:     0
Younger Sibling PID:   655
Youngest Child PID:    0
Start Time:            279883783003
User Time:             1 jiffies
System Time:           0 jiffies
Children User Time:    0 jiffies
Children System Time:  0 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               sleep
Pending Signals:       0xa00
Open File Descriptors: 3
===============================================
```

So signals work as expected - running processes handle signals immediately (USR1 killed the sleep process), but stopped processes queue them up. You can see 0x200 for USR1, then 0xa00 after adding USR2.

Testing file descriptor count:

./test 1 and ./test $$
```
root@OpenWrt:/mnt# ./test 1
===============================================
Process Information for PID: 1
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            1
Parent PID:            0
Older Sibling PID:     0
Younger Sibling PID:   0
Youngest Child PID:    638
Start Time:            65971246
User Time:             24 jiffies
System Time:           494 jiffies
Children User Time:    313319981 jiffies
Children System Time:  270282260 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               procd
Pending Signals:       0x0
Open File Descriptors: 8
===============================================
root@OpenWrt:/mnt# ./test $$
===============================================
Process Information for PID: 265
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            265
Parent PID:            1
Older Sibling PID:     264
Younger Sibling PID:   266
Youngest Child PID:    663
Start Time:            7268315879
User Time:             1 jiffies
System Time:           12 jiffies
Children User Time:    3587551 jiffies
Children System Time:  69885885 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               ash
Pending Signals:       0x0
Open File Descriptors: 4
===============================================
```

File descriptor counts look reasonable - init has 8, shell has 4, simple sleep process has 3.

Testing system stability:

Multiple consecutive calls
```
root@OpenWrt:/mnt# ./test 1
===============================================
Process Information for PID: 1
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            1
Parent PID:            0
Older Sibling PID:     0
Younger Sibling PID:   0
Youngest Child PID:    638
Start Time:            65971246
User Time:             24 jiffies
System Time:           494 jiffies
Children User Time:    313319981 jiffies
Children System Time:  270282260 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               procd
Pending Signals:       0x0
Open File Descriptors: 8
===============================================
root@OpenWrt:/mnt# ./test $$
===============================================
Process Information for PID: 265
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            265
Parent PID:            1
Older Sibling PID:     264
Younger Sibling PID:   266
Youngest Child PID:    663
Start Time:            7268315879
User Time:             1 jiffies
System Time:           12 jiffies
Children User Time:    3587551 jiffies
Children System Time:  69885885 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               ash
Pending Signals:       0x0
Open File Descriptors: 4
===============================================
root@OpenWrt:/mnt# ./exp2_s~1
My PID: 664
Calling prinfo on myself...
State: 0 (RUNNING)
Command: exp2_s~1
Parent PID: 265
root@OpenWrt:/mnt# ./test 99999
prinfo syscall failed: Invalid argument
Error code: 22
Process with PID 99999 does not exist or invalid argument
root@OpenWrt:/mnt# ./test 1
===============================================
Process Information for PID: 1
===============================================
State:                 1 (INTERRUPTIBLE)
Process ID:            1
Parent PID:            0
Older Sibling PID:     0
Younger Sibling PID:   0
Youngest Child PID:    638
Start Time:            65971246
User Time:             24 jiffies
System Time:           494 jiffies
Children User Time:    313319981 jiffies
Children System Time:  270282260 jiffies
Real UID:              0
Effective UID:         0
Saved UID:             0
Command:               procd
Pending Signals:       0x0
Open File Descriptors: 8
===============================================
```

System stayed stable through all these tests. No hangs, no crashes.

Testing error handling:

Invalid PID test
```
root@OpenWrt:/mnt# ./test 99999
prinfo syscall failed: Invalid argument
Error code: 22
Process with PID 99999 does not exist or invalid argument
```

Returns EINVAL (errno 22) for invalid PIDs. Handles errors properly without crashing.
