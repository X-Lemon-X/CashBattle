cmake_minimum_required(VERSION 3.21)
project(CashBattle VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Multimedia Test)

# Rules and question files: Qt Core only, no windows.
add_library(cashcore STATIC
    src/core/questions.cpp src/core/questions.h
    src/core/game.cpp src/core/game.h
    src/core/texts.cpp src/core/texts.h)
target_include_directories(cashcore PUBLIC src/core)
target_link_libraries(cashcore PUBLIC Qt6::Core)
target_compile_options(cashcore PUBLIC
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8> $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>)

set(APP_SOURCES
    src/app/setup.cpp src/app/setup.h
    src/app/game_controller.cpp src/app/game_controller.h)
set(QML_FILES Main SetupPage JudgePage PlayersView HelpOverlay ActionButton TeamButton
    BodyText Heading Panel KeyBadge TextButton Stepper Toggle Field Tip Theme)
list(TRANSFORM QML_FILES REPLACE "(.+)" "qml/\\1.qml")
foreach(file ${QML_FILES})
    # Without the qml/ folder, next to the generated qmldir. Otherwise Theme is not found.
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# The program and the test of its windows are built from the same screens.
function(add_screens target)
    target_include_directories(${target} PRIVATE src/app)
    target_link_libraries(${target} PRIVATE
        cashcore Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia)
    qt_add_qml_module(${target}
        URI CashBattleUi
        VERSION 2.0
        RESOURCE_PREFIX /
        OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml_${target}/CashBattleUi
        QML_FILES ${QML_FILES})
    qt_add_resources(${target} assets PREFIX / FILES
        i18n/pl.json i18n/en.json assets/icon/cashbattle.png
        assets/fonts/Inter-Regular.otf assets/fonts/Inter-SemiBold.otf
        assets/fonts/Inter-ExtraBold.otf assets/fonts/DSEG7Classic-Bold.ttf)
endfunction()

qt_add_executable(CashBattle src/app/main.cpp ${APP_SOURCES})
set_target_properties(CashBattle PROPERTIES WIN32_EXECUTABLE TRUE) # no console window
add_screens(CashBattle)
if(WIN32)
    enable_language(RC)
    target_sources(CashBattle PRIVATE assets/icon/cashbattle.rc)
endif()

enable_testing()
foreach(name questions game texts)
    add_executable(test_${name} tests/test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE cashcore Qt6::Test)
    target_compile_definitions(test_${name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
qt_add_executable(test_ui tests/test_ui.cpp ${APP_SOURCES})
add_screens(test_ui)
target_link_libraries(test_ui PRIVATE Qt6::Test)
add_test(NAME ui COMMAND test_ui)
# Without a display there may be no usable graphics card either, so draw in software.
set_tests_properties(ui PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
# A stuck test must fail, not block the build for half an hour.
set_tests_properties(questions game texts ui PROPERTIES TIMEOUT 120)

install(TARGETS CashBattle RUNTIME DESTINATION .)
# Listed one by one: the folder may also hold private question files.
install(FILES questions/example-pl.txt questions/example-en.txt questions/konar-pl.txt
    DESTINATION questions)
install(DIRECTORY questions/sounds DESTINATION questions)
install(FILES README.md LICENSE DESTINATION .)
