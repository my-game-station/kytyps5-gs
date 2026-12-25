# kytyps5-adapter: the MyGS extension adapter (protocol 2). QtCore event loop, no widgets.
# Built next to kyty_emulator and installed at the package root, so $ORIGIN/lib finds Qt.
find_package(Qt6 6.8 COMPONENTS Core Gui Network REQUIRED)

set(mygs_adapter_lib_sources
	framing.cpp framing.h
	reply.h
	adapterState.cpp adapterState.h
	settings.cpp settings.h
	page.cpp page.h
	library.cpp library.h
	actions.cpp actions.h
	fetchResult.h
	trophyItems.cpp trophyItems.h
	launchPlan.cpp launchPlan.h
	adapter.cpp adapter.h)

# Everything but main(): linked into the adapter and into the tests.
add_library(kyty_mygs_adapter_core STATIC ${mygs_adapter_lib_sources})
set_target_properties(kyty_mygs_adapter_core PROPERTIES AUTOMOC ON)
target_include_directories(kyty_mygs_adapter_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(kyty_mygs_adapter_core PUBLIC kyty_launcher_core)
# hello.version, and (P2-6) the manifest version, come from the CMake project version plus
# MYGS_VERSION_SUFFIX (KYTY_MYGS_VERSION, set in the top-level CMakeLists.txt).
target_compile_definitions(kyty_mygs_adapter_core PUBLIC KYTY_MYGS_ADAPTER_VERSION="${KYTY_MYGS_VERSION}")
if (CLANG AND NOT KYTY_CLANG_CL)
	target_compile_options(kyty_mygs_adapter_core PRIVATE -frtti)
endif()

add_executable(kytyps5-adapter main.cpp)
set_target_properties(kytyps5-adapter PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:kyty_emulator>")
target_link_libraries(kytyps5-adapter PRIVATE kyty_mygs_adapter_core)
if (CLANG AND NOT KYTY_CLANG_CL)
	target_compile_options(kytyps5-adapter PRIVATE -frtti)
endif()
if(LINUX)
	set_target_properties(kytyps5-adapter PROPERTIES
		INSTALL_RPATH "$ORIGIN/lib"
		BUILD_WITH_INSTALL_RPATH FALSE
		LINK_FLAGS "${KYTY_LD_OPTIONS} -Wl,--disable-new-dtags")
	target_link_options(kytyps5-adapter PRIVATE $<$<CONFIG:Release>:-Wl,--strip-all>)
endif()
install(TARGETS kytyps5-adapter RUNTIME DESTINATION .)
# The adapter puts the preset into each launch.plan env (next to the adapter, as in the release).
install(FILES "${CMAKE_SOURCE_DIR}/tools/u59-preset.json" DESTINATION .)

if(BUILD_TESTING)
	find_package(Qt6 REQUIRED COMPONENTS Test)
	add_executable(kyty_mygs_adapter_tests tests/adapterTests.cpp)
	target_link_libraries(kyty_mygs_adapter_tests PRIVATE kyty_mygs_adapter_core Qt6::Core Qt6::Gui)
	if (CLANG AND NOT KYTY_CLANG_CL)
		target_compile_options(kyty_mygs_adapter_tests PRIVATE -frtti)
	endif()
	target_compile_definitions(kyty_mygs_adapter_tests PRIVATE
		KYTY_TEST_ADAPTER="$<TARGET_FILE:kytyps5-adapter>"
		KYTY_TEST_PRESET="${CMAKE_SOURCE_DIR}/tools/u59-preset.json"
		KYTY_TEST_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
	add_dependencies(kyty_mygs_adapter_tests kytyps5-adapter)
	add_test(NAME kyty_mygs_adapter COMMAND kyty_mygs_adapter_tests)
	set_tests_properties(kyty_mygs_adapter PROPERTIES TIMEOUT 120
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
	# The same checks against a `cmake --install` tree: a package without the icons fails.
	add_test(NAME kyty_mygs_adapter_install COMMAND "${CMAKE_COMMAND}"
		-DBUILD_DIR=${CMAKE_BINARY_DIR} -DTESTER=$<TARGET_FILE:kyty_mygs_adapter_tests>
		-P "${CMAKE_CURRENT_SOURCE_DIR}/tests/installedIcons.cmake")
	set_tests_properties(kyty_mygs_adapter_install PROPERTIES TIMEOUT 300
		SKIP_REGULAR_EXPRESSION "SKIP: ")
endif()
