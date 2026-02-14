/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        vendor/module_limits/CUpgradeLimits.hpp
 *  PURPOSE:     Upgrade vehicle limits
 *
 *****************************************************************************/

class CUpgradeLimits;

class CUpgradeLimits
{
public:
	static bool IsValidUpgrade(unsigned short usUpgrade) 
	{
		return usUpgrade >= 1000 && usUpgrade <= 1193 || usUpgrade >= 1470 && usUpgrade <= 1482;
	}

	static bool IsValidWheels(unsigned short usWheels) 
	{
		return usWheels == 1025 || usWheels == 1073 || usWheels == 1074 || usWheels == 1075 || usWheels == 1076 || usWheels == 1077 ||
			   usWheels == 1078 || usWheels == 1079 || usWheels == 1080 || usWheels == 1081 || usWheels == 1082 || usWheels == 1083 ||
			   usWheels == 1084 || usWheels == 1085 || usWheels == 1096 || usWheels == 1097 || usWheels == 1098 || usWheels >= 1470 && 
			   usWheels <= 1482;
	}

	static bool IsValidSpoiler(unsigned short usSpoiler)
	{
		return usSpoiler == 1000 || usSpoiler == 1001 || usSpoiler == 1002 || usSpoiler == 1003 || usSpoiler == 1014 ||
			   usSpoiler == 1015 || usSpoiler == 1016 || usSpoiler == 1023 || usSpoiler == 1049 || usSpoiler == 1050 ||
			   usSpoiler == 1058 || usSpoiler == 1060 || usSpoiler == 1138 || usSpoiler == 1139 || usSpoiler == 1146 ||
			   usSpoiler == 1147 || usSpoiler == 1158 || usSpoiler == 1162 || usSpoiler == 1163 || usSpoiler == 1164;
	}

	static bool IsValidSideSkirt(unsigned short usSideSkirt)
	{
		return usSideSkirt == 1007 || usSideSkirt == 1017 || usSideSkirt == 1026 || usSideSkirt == 1027 || usSideSkirt == 1030 ||
			   usSideSkirt == 1031 || usSideSkirt == 1036 || usSideSkirt == 1039 || usSideSkirt == 1040 || usSideSkirt == 1041 ||
			   usSideSkirt == 1042 || usSideSkirt == 1047 || usSideSkirt == 1048 || usSideSkirt == 1051 || usSideSkirt == 1052 ||
			   usSideSkirt == 1056 || usSideSkirt == 1057 || usSideSkirt == 1062 || usSideSkirt == 1063 || usSideSkirt == 1069 ||
			   usSideSkirt == 1070 || usSideSkirt == 1071 || usSideSkirt == 1072 || usSideSkirt == 1090 || usSideSkirt == 1093 ||
			   usSideSkirt == 1094 || usSideSkirt == 1095 || usSideSkirt == 1099 || usSideSkirt == 1101 || usSideSkirt == 1102 ||
			   usSideSkirt == 1106 || usSideSkirt == 1107 || usSideSkirt == 1108 || usSideSkirt == 1118 || usSideSkirt == 1119 ||
			   usSideSkirt == 1120 || usSideSkirt == 1121 || usSideSkirt == 1122 || usSideSkirt == 1124 || usSideSkirt == 1133 ||
			   usSideSkirt == 1134 || usSideSkirt == 1137;
	}

	static bool IsValidBonet(unsigned short usBonet)
	{
		return usBonet == 1011 || usBonet == 1012 || usBonet == 1111 || usBonet == 1112 || usBonet == 1142 || usBonet == 1143 ||
			   usBonet == 1144 || usBonet == 1145;
	}

	static bool IsValidVent(unsigned short usVent)
	{
		return usVent == 1004 || usVent == 1005 || usVent == 1142 || usVent == 1143 || usVent == 1144 || usVent == 1145;
	}

	static bool IsValidFrontBullbars(unsigned short usFrontBullbars)
	{
		return usFrontBullbars == 1115 || usFrontBullbars == 1116;
	}

	static bool IsValidRearBullbars(unsigned short usRearBullbars)
	{
		return usRearBullbars == 1109 || usRearBullbars == 1110;
	}

	static bool IsValidLamps(unsigned short usLamps)
	{
		return usLamps == 1013 || usLamps == 1024;
	}

	static bool IsValidRoof(unsigned short usRoof)
	{
		return usRoof == 1006 || usRoof == 1032 || usRoof == 1033 || usRoof == 1035 || usRoof == 1038 || usRoof == 1053 ||
			   usRoof == 1054 || usRoof == 1055 || usRoof == 1061 || usRoof == 1067 || usRoof == 1068 || usRoof == 1088 ||
			   usRoof == 1091 || usRoof == 1103 || usRoof == 1128 || usRoof == 1130 || usRoof == 1131;
	}

	static bool IsValidNitro(unsigned short usNitro)
	{
		return usNitro == 1008 || usNitro == 1009 || usNitro == 1010;
	}

	static bool IsValidHydraulics(unsigned short usHydraulics)
	{
		return usHydraulics == 1087;
	}

	static bool IsValidStereo(unsigned short usStereo)
	{
		return usStereo == 1086;
	}

	static bool IsValidExhaust(unsigned short usExhaust)
	{
		return usExhaust == 1018 || usExhaust == 1019 || usExhaust == 1020 || usExhaust == 1021 || usExhaust == 1022 ||
			   usExhaust == 1028 || usExhaust == 1029 || usExhaust == 1034 || usExhaust == 1037 || usExhaust == 1043 ||
			   usExhaust == 1044 || usExhaust == 1045 || usExhaust == 1046 || usExhaust == 1059 || usExhaust == 1064 ||
			   usExhaust == 1065 || usExhaust == 1066 || usExhaust == 1089 || usExhaust == 1092 || usExhaust == 1104 ||
			   usExhaust == 1105 || usExhaust == 1113 || usExhaust == 1114 || usExhaust == 1126 || usExhaust == 1127 ||
			   usExhaust == 1129 || usExhaust == 1132 || usExhaust == 1135 || usExhaust == 1136;
	}

	static bool IsValidFrontBumper(unsigned short usFrontBumper)
	{
		return usFrontBumper == 1117 || usFrontBumper == 1152 || usFrontBumper == 1153 || usFrontBumper == 1155 ||
			   usFrontBumper == 1157 || usFrontBumper == 1160 || usFrontBumper == 1165 || usFrontBumper == 1166 ||
			   usFrontBumper == 1169 || usFrontBumper == 1170 || usFrontBumper == 1171 || usFrontBumper == 1172 ||
			   usFrontBumper == 1173 || usFrontBumper == 1174 || usFrontBumper == 1175 || usFrontBumper == 1179 ||
			   usFrontBumper == 1181 || usFrontBumper == 1182 || usFrontBumper == 1185 || usFrontBumper == 1188 ||
			   usFrontBumper == 1189 || usFrontBumper == 1190 || usFrontBumper == 1191;
	}

	static bool IsValidRearBumper(unsigned short usRearBumper)
	{
		return usRearBumper == 1140 || usRearBumper == 1141 || usRearBumper == 1148 || usRearBumper == 1149 || usRearBumper == 1150 ||
			   usRearBumper == 1151 || usRearBumper == 1154 || usRearBumper == 1156 || usRearBumper == 1159 || usRearBumper == 1161 ||
			   usRearBumper == 1167 || usRearBumper == 1168 || usRearBumper == 1176 || usRearBumper == 1177 || usRearBumper == 1178 ||
			   usRearBumper == 1180 || usRearBumper == 1183 || usRearBumper == 1184 || usRearBumper == 1186 || usRearBumper == 1187 ||
			   usRearBumper == 1192 || usRearBumper == 1193;
	}

	static bool IsValidMisc(unsigned short usMisc)
	{
		return usMisc == 1100 || usMisc == 1123 || usMisc == 1125;
	}
};