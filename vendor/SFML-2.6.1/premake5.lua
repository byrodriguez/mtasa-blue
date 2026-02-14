project "SFML"
	language "C++"
	kind "StaticLib"
	targetname "SFML"

	includedirs {
		"lib",
		"include/SFML"
	}

	--defines {
	--	"CEGUIBASE_EXPORTS",
	--	"_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING"
	--}

	vpaths {
		["Headers/*"] = "include/**.hpp",
		["*"] = "premake5.lua"
	}

	files {
		"premake5.lua",
		"include/**.hpp",
	}

	--excludes {
	--	"src/renderers/**",
	--	"src/pcre/ucptypetable.c",
	--	"src/pcre/ucptable.c",
	--	"src/pcre/ucp.c"
	--}

	filter "architecture:not x86"
		flags { "ExcludeFromBuild" }
	
	filter "system:not windows"
		flags { "ExcludeFromBuild" }

	filter {"system:windows"}
		linkoptions { "/ignore:4221" }
		disablewarnings { "4221" }
