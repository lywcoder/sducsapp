break *0x1400016ef
run exploit4_probe.txt
print $rbp
x/gx $rbp-0x8
x/gx $rbp
print $rbp-0x50
continue
quit
