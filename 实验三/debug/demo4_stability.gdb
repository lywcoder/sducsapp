break *0x1400016ef
run exploit4_probe.txt
x/gx $rbp-0x8
print $rbp
continue
quit
