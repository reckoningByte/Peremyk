cmake_minimum_required(VERSION 3.19)
project(Peremyk LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(Peremyk
    WIN32 MACOSX_BUNDLE
    main.cpp
    messages.h
    mainwindow.cpp
    mainwindow.h
    hotkeyedit.cpp
    hotkeyedit.h
    flags.cpp
    flags.h
    language.cpp
    language.h
    keyboard.cpp
    keyboard.h
    selection.cpp
    selection.h
    converter.h
    converter.cpp
    app.rc
)

# іконка всередині програми, у коді це ":/icons/peremyk.ico"
qt_add_resources(Peremyk "icons"
    PREFIX "/"
    FILES
        icons/peremyk.ico
)

target_link_libraries(Peremyk
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS Peremyk
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Peremyk
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# тести перетворювача: окрема програма без Qt
add_executable(converter_tests converter_tests.cpp converter.cpp)

if(MSVC)
    target_compile_options(converter_tests PRIVATE /utf-8)
endif()
