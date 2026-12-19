"""Materials of the character's gear. Textures: tools/textures/gear_textures.py. No lights on him (owner, 19/12/2026)."""
from prop_kit import mat

POL = mat("M_Polymer", "T_Gear_Polymer", tile=.25)
MET = mat("M_Metal", "T_Gear_Metal", tile=.25)
PLT = mat("M_Plate", "T_Gear_Plate", tile=.25)  # frames and worn edges of the polymer
EDG = mat("M_Edge", "T_Gear_Edge", tile=.25)  # the rubbed corners of the plates
GRI = mat("M_Grille", "T_Gear_Grille", tile=.02)
RUB = mat("M_Rubber", "T_Gear_Rubber", tile=.25)
WEB = mat("M_Webbing", "T_Gear_Webbing", tile=.1)
CLO = mat("M_Cloth", "T_Gear_Cloth", tile=.1)
COW = mat("M_Cowl", "T_Gear_Cowl")  # its own picture (cowl_textures.py)
FAC = mat("M_Face", "T_Gear_Face")
