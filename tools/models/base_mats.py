"""Materials shared by the base pieces (REQ-05, 07, 08). Textures: tools/textures/base_textures.py."""
from prop_kit import mat

CON = mat("M_Concrete", "T_Base_Concrete", tile=2)
MET = mat("M_Metal", "T_Base_Metal", tile=2)
STL = mat("M_Steel", "T_Base_Steel", tile=1)
WOD = mat("M_Wood", "T_Base_Wood", tile=1)       # grain along u: use grain=<axis> on boards
CAN = mat("M_Canvas", "T_Base_Canvas", tile=1)
DRK = mat("M_Dark", color=(0.17, 0.18, 0.18))
INN = mat("M_Inside", color=(0.66, 0.65, 0.59))
RED = mat("M_Red", color=(0.66, 0.17, 0.13))
YEL = mat("M_Yellow", color=(0.74, 0.58, 0.20))
AMB = mat("M_Amber", color=(0.55, 0.36, 0.14))
LGT = mat("M_Bulb", color=(0.90, 0.89, 0.80))
GLS = mat("M_Glass", color=(0.30, 0.36, 0.40))
