cmake_minimum_required(VERSION 3.16)

qt_add_executable(transport_catalogue_gui
	main.cpp
	widget.h widget.cpp
	file_box.h file_box.cpp
	working_area.h working_area.cpp
)

target_link_libraries(transport_catalogue_gui PRIVATE
	Qt6::Widgets
	Qt6::SvgWidgets
)

set_target_properties(transport_catalogue_gui PROPERTIES
	WIN32_EXECUTABLE ON
	MACOSX_BUNDLE ON
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
