group("SourceSDK")
	project("vgui_controls")
		kind("StaticLib")
		warnings("Default")
		location("../../projects/" .. os.target() .. "/" .. _ACTION)
		targetdir("%{prj.location}/%{cfg.architecture}/%{cfg.buildcfg}")
		debugdir("%{prj.location}/%{cfg.architecture}/%{cfg.buildcfg}")
		objdir("!%{prj.location}/%{cfg.architecture}/%{cfg.buildcfg}/intermediate/%{prj.name}")
		defines({"RAD_TELEMETRY_DISABLED", "VERSION_SAFE_STEAM_API_INTERFACES"})
		externalincludedirs({
			"../../public",
			"../../public/tier0",
			"../../public/tier1",
			"../../common"
		})
		files({
			"AnalogBar.cpp",
			"AnimatingImagePanel.cpp",
			"AnimationController.cpp",
			"BitmapImagePanel.cpp",
			"BuildFactoryHelper.cpp",
			"BuildGroup.cpp",
			"BuildModeDialog.cpp",
			"Button.cpp",
			"CheckButton.cpp",
			"CheckButtonList.cpp",
			"CircularProgressBar.cpp",
			"ComboBox.cpp",
			"consoledialog.cpp",
			"ControllerMap.cpp",
			"controls.cpp",
			"cvartogglecheckbutton.cpp",
			"DirectorySelectDialog.cpp",
			"Divider.cpp",
			"EditablePanel.cpp",
			"ExpandButton.cpp",
			"FileOpenDialog.cpp",
			"FileOpenStateMachine.cpp",
			"FocusNavGroup.cpp",
			"Frame.cpp",
			"GraphPanel.cpp",
			"Image.cpp",
			"ImageList.cpp",
			"ImagePanel.cpp",
			"InputDialog.cpp",
			"KeyBindingHelpDialog.cpp",
			"KeyBoardEditorDialog.cpp",
			"KeyRepeat.cpp",
			"Label.cpp",
			"ListPanel.cpp",
			"ListViewPanel.cpp",
			"Menu.cpp",
			"MenuBar.cpp",
			"MenuButton.cpp",
			"MenuItem.cpp",
			"MessageBox.cpp",
			"MessageDialog.cpp",
			"Panel.cpp",
			"PanelListPanel.cpp",
			"ProgressBar.cpp",
			"ProgressBox.cpp",
			"PropertyDialog.cpp",
			"PropertyPage.cpp",
			"PropertySheet.cpp",
			"QueryBox.cpp",
			"RadioButton.cpp",
			"RichText.cpp",
			"RotatingProgressBar.cpp",
			"savedocumentquery.cpp",
			"ScalableImagePanel.cpp",
			"ScrollableEditablePanel.cpp",
			"ScrollBar.cpp",
			"ScrollBarSlider.cpp",
			"SectionedListPanel.cpp",
			"Slider.cpp",
			"Splitter.cpp",
			"subrectimage.cpp",
			"TextEntry.cpp",
			"TextImage.cpp",
			"ToggleButton.cpp",
			"Tooltip.cpp",
			"ToolWindow.cpp",
			"TreeView.cpp",
			"TreeViewListControl.cpp",
			"URLLabel.cpp",
			"WizardPanel.cpp",
			"WizardSubPanel.cpp",
			"../src/vgui_key_translation.cpp",
			"../../public/filesystem_helpers.cpp"
		})
		vpaths({["Source files/*"] = "*.cpp"})

		IncludeSDKCommon()
		IncludeSDKTier0()
		IncludeSDKTier1()

		filter("system:windows")
			defines({"_DLL_EXT=.dll", "WIN32", "_WIN32", "COMPILER_MSVC"})

		filter({"system:windows", "platforms:x86_64"})
			defines({"COMPILER_MSVC64", "WIN64", "_WIN64"})

		filter({"platforms:x86_64"})
			defines("PLATFORM_64BITS")

		filter("system:linux")
			disablewarnings({
				"unused-local-typedefs",
				"unused-parameter",
				"unknown-pragmas",
				"invalid-offsetof"
			})
			defines({"_DLL_EXT=.so", "COMPILER_GCC", "POSIX", "_POSIX", "LINUX", "_LINUX", "GNUC", "NO_MALLOC_OVERRIDE"})
