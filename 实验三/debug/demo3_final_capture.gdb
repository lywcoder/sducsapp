break attack
run exploit3_probe.txt
print $rbp
x/gx $rbp
print &win_function
print &phase
continue
quit
