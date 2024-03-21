import math
p = 0
n = -6
last = 0
thresh = []
values = []

for i in range(1, 1100000):
    f = i * .001
    l = math.log1p(f)
    # print(F"log({f}) == {l}")
    if (i == 1):
        thresh.append(f)
        values.append(l)
        
    if (l < 0):
        if l - n >= 0:
            print(f"took {i} cycles to reach {n}")
            thresh.append(f)
            values.append(l)
            n += 1
    else:
        if l - p >= 0:
            print(f"took {i} cycles to reach {p}")
            thresh.append(f)
            values.append(l)
            p += 1
    
    last = l
    # l = math.log(i + .5)
    # print(F"log({i + .5}) == {l}")
    
    
max_val = values[-1]
for i in range(len(thresh)):
    print(f"value: log({thresh[i]:.3f}) == {values[i]:.3f} :: [{values[i] / max_val:.3f}] | [{(max_val / values[i]) if values[i] != 0 else 0:.3f}]")
    
max_thresh = thresh[-1]
for i in range(len(thresh)):
    print(f"thresh: log({thresh[i]:.3f}) == {values[i]:.3f} :: [{thresh[i] / max_thresh:.3f}] | [{(max_thresh / thresh[i]) if values[i] != 0 else 0:.3f}]")
    
for i in range(len(thresh)):
    if i > 0:
        print(f"step: log({thresh[i - 1]:.3f}) - log({thresh[i]:.3f}) | value == {values[i]:.3f} | diff == {thresh[i] - thresh[i - 1]:.3f}")