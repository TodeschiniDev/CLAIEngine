// Names of the bones of a human skeleton, whatever rig they come from.
#pragma once
#include <string>

// Same bone under different names: "mixamorig:LeftForeArm" and "Left_LowerArm" give "leftlowerarm"
// (Mixamo names become the Unity humanoid ones used by Tripo and the Asset Store).
std::string humanoid_name(const char* bone);
