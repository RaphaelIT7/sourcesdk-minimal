local current_dir = _SCRIPT_DIR

function IncludeSDKVGUIControls()
	local refcount = IncludePackage("sourcesdk_vgui_controls")

	local _project = project()

	externalincludedirs(current_dir .. "/../../public/vgui_controls")
	links("vgui_controls")

	if refcount == 1 then
		dofile(current_dir .. "/premake5_create_project.lua")
	end

	project(_project.name)
end
