break attack
run exploit3_probe.txt
print $rbp
print &win_function
print &phase
set *(unsigned long long*)($rbp+8) = (unsigned long long)&win_function
set *(unsigned long long*)($rbp+16) = (unsigned long long)&phase + 0x1c
continue
quit
