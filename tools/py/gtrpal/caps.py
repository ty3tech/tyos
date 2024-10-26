from gtrpal.__init__ import *
from sys import stdout
import yaml


class Caps:
    HW = "HW"
    HAL = "HAL"
    SYS = "SYS"
    def __init__(self, hw, hal, sys):
        self.hw = hw
        self.hal = hal
        self.sys = sys
        self.all = hw + hal + sys
    

class Cap:
    def __init__(self, name, type, parent=None):
        self.name = name
        self.type = type
        self.reqs = None
        self.parent = parent
        self.symbol = f"CAPS_{type.upper()}_" + (f"{parent.upper()}_" if parent else "") + name.upper()
    
    def add_req(self, req):
        if self.reqs == None:
            self.reqs = [req]
        else:
            self.reqs.append(req)
    
    def __str__(self):
        return f"{self.symbol}"



def load_caps_in():
    CAPS_IN_FILE = GTRPAL_CONFIG_DIR["caps.in.yml"]
    
    with CAPS_IN_FILE.open() as file:
        capsIn = yaml.load(file, Loader=yaml.FullLoader)
    
    hw = []
    hal = []
    sys = []
    
    for cap in capsIn["hw"]:
        hw.append(Cap(cap, Caps.HW))
        
    if "hal" in capsIn:
        for cap in capsIn["hal"]:
            hal.append(Cap(cap, Caps.HAL))
    
    for hwCap in hw:
        # implicitely create any missing hal caps
        halCap = first(hal, lambda halCap: halCap.name == hwCap.name)
        
        if not halCap:
            halCap = Cap(hwCap.name, Caps.HAL)
            halCap.add_req(hwCap)
            hal.append(halCap)
        else:
            halCap.add_req(hwCap)
            
    
    for grp in capsIn["sys"]:
        grpCaps = capsIn["sys"][grp]
        
        for cap in grpCaps:
            if isinstance(cap, str):
                sys.append(Cap(cap, Caps.SYS, parent=grp))
            else:
                for sub in cap:
                    sysCap = Cap(sub, Caps.SYS, parent=grp)
                    
                    for req in cap[sub]:
                        sysCap.add_req(req)
                        
                    sys.append(sysCap)
            

    caps = Caps(hw, hal, sys)
    
    for sysCap in sys:
        if sysCap.reqs:
            sysReqs = sysCap.reqs.copy()
            sysCap.reqs.clear()
            
            for req in sysReqs:
                reqCap = first(caps.all, lambda cap: cap.symbol == F"CAPS_{req}")
                
                if reqCap:
                    log(f"Requirement '{req}' for '{sysCap.name}' found")
                    sysCap.add_req(reqCap)
                else:
                    error(f"Requirement '{req}' for '{sysCap.name}' not found")
            
    
    CAPS_OUT_CMAKE = GTRPAL_CMAKE_DIR["caps.out.cmake"]
    caps_out_txt = ""
    caps_out_txt += "set_property(GLOBAL PROPERTY HW_CAPS\n"
    for hwCap in caps.hw:
        caps_out_txt += f"    {hwCap}\n"
    caps_out_txt += ")\n"
    caps_out_txt += "set_property(GLOBAL PROPERTY HAL_CAPS\n"
    for halCap in caps.hal:
        caps_out_txt += f"    {halCap}\n"
    caps_out_txt += ")\n"
    caps_out_txt += "set_property(GLOBAL PROPERTY SYS_CAPS\n"
    for sysCap in caps.sys:
        caps_out_txt += f"    {sysCap}\n"
    caps_out_txt += ")\n"
    CAPS_OUT_CMAKE.write(caps_out_txt)
    
    



if __name__ == "__main__":
    load_caps_in()