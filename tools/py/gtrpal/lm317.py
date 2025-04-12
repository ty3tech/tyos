


# The LM217, LM317 provides an internal reference voltage of 1.25 V between the output and adjustments
# terminals. This is used to set a constant current flow across an external resistor divider (see Figure 6. Basic
# adjustable regulator), giving an output voltage VO of:
#####################################
# VO = VREF (1 + R2/R1) + IADJ R2   #
#####################################
# The device was designed to minimize the term IADJ (100 μA max) and to maintain it very constant with line and
# load changes. Usually, the error term IADJ × R2 can be neglected. To obtain the previous requirement, all the
# regulator quiescent current is returned to the output terminal, imposing a minimum load current condition. If the
# load is insufficient, the output voltage will rise. Since the LM217, LM317 is a floating regulator and "sees" only the
# input-to- output differential voltage, supplies of very high voltage with respect to ground can be regulated as long
# as the maximum input-to-output differential is not exceeded. Furthermore, programmable regulators are easily
# obtainable and, by connecting a fixed resistor between the adjustment and output, the device can be used as a
# precision current regulator. In order to optimize the load regulation, the current set resistor R1 (see Figure 6. Basic
# adjustable regulator) should be tied as close as possible to the regulator, while the ground terminal of R2 should
# be near the ground of the load to provide remote ground sensing. Performance may be improved with added
# capacitance as follow:
# •
# •
# •
# An input bypass capacitor of 0.1 μF
# An adjustment terminal to ground 10 μF capacitor to improve the ripple rejection of about 15 dB (CADJ).
# An 1 μF tantalum (or 25 μF Aluminium electrolytic) capacitor on the output to improve transient response.
# In addition to external capacitors, it is good practice to add protection diodes, as shown in figure below D1
# protect the device against input short circuit, while D2 protect against output short circuit for capacitance
# discharging.

resistors = [
    68, 82, 100, 120, 150, 180, 200, 220, 270,
    330, 390, 470, 510, 560, 680, 820, 1000, 1200,
    1500, 1800, 2000, 2200, 2700, 3000, 3300, 3900, 4700,
]

vref = 1.25
vtarget = 1.65
iadj = 0.0001
r1 = 390
r2 = 120
vout = vref * (1 + (r2 / r1)) + (iadj * r2)
print(f"VOUT={vout}, R2={r2}, R1={r1}")



# vref = 1.25
# vtarget = 1.65
# iadj = 0.0001
# r1 = 680
# r2 = (vtarget / vref - 1) * r1 + (iadj * r2)
# print(f"VOUT={vtarget}, R2={r2}, R1={r1}")



def find_r2(vtarget, r1):
    vref = 1.25
    iadj = 0.0001
    r2_calc = (vtarget / vref - 1) * r1
    
    closest_r2 = None
    closest_diff = None
    
    for rt in resistors:
        if closest_r2 is None or abs(rt - r2_calc) < closest_diff:
            closest_r2 = rt
            closest_diff = abs(rt - r2_calc)
    
    vresult = vref * (1 + (closest_r2 / r1)) + (iadj * closest_r2)
    
    print(f"VOUT={vresult}, R1={r1}, R2={closest_r2}")

    return (vresult, closest_r2)
    

vtarget = 1.65
vclosest = None
vdiff = None
best_r2 = None
best_r1 = None

for r in resistors:
    vout, r2 = find_r2(1.65, r)
    if vclosest is None or abs(vout - vtarget) < vdiff:
        vclosest = vout
        vdiff = abs(vout - vtarget)
        best_r2 = r2
        best_r1 = r

print(f"closest match: VOUT={vclosest}, R1={best_r1}, R2={best_r2}")