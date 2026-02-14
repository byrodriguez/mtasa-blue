project "Module Limits"
	language "C++"
	kind "StaticLib"
	targetname "Module Limits"

	vpaths {
		["Headers/*"] = "*.hpp",
		["*"] = "premake5.lua"
	}

	files {
		"premake5.lua",
		"*.hpp",
	}

	filter "architecture:x64"
		flags { "ExcludeFromBuild" }
	filter "system:not windows"
		flags { "ExcludeFromBuild" }
