cmake_minimum_required(VERSION 3.16)
project(AirplaneShooter VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Executable Target Definition ──────────────────────────────────────────────
add_executable(airplane_shooter 
    src/main.cpp
)
target_include_directories(airplane_shooter PRIVATE include)

# ── Windows Build Engine (Manual Compilation Wrapper) ─────────────────────────
if(WIN32)
    include(FetchContent)
    
    FetchContent_Declare(
        pdcurses_repo
        GIT_REPOSITORY https://github.com/wmcbrine/PDCurses.git
        GIT_TAG        3.9
    )
    
    # We populate the repository manually so we can extract the raw source files
    FetchContent_GetProperties(pdcurses_repo)
    if(NOT pdcurses_repo_POPULATED)
        FetchContent_Populate(pdcurses_repo)
        
        # Gather PDCurses core files along with the Win32 Console platform layer
        file(GLOB PDCURSES_SOURCES 
            "${pdcurses_repo_SOURCE_DIR}/pdcurses/*.c" 
            "${pdcurses_repo_SOURCE_DIR}/wincon/*.c"
        )
        
        # Create a real, local static library target using the source files
        add_library(pdcurses STATIC ${PDCURSES_SOURCES})
        
        # Configure the compiled target dependencies and definitions
        target_compile_definitions(pdcurses PRIVATE PDC_WIDE)
        target_include_directories(pdcurses PUBLIC "${pdcurses_repo_SOURCE_DIR}")
        
        # Link against standard native Windows console APIs
        target_link_libraries(pdcurses PRIVATE user32 advapi32)
    endif()
    
    # Link the newly defined local static library straight into your game
    target_include_directories(airplane_shooter PRIVATE "${pdcurses_repo_SOURCE_DIR}")
    target_link_libraries(airplane_shooter PRIVATE pdcurses)
    target_compile_definitions(airplane_shooter PRIVATE PDC_WIDE) 

# ── Unix Build Engine (Native Scanning Route) ─────────────────────────────────
else()
    find_package(Curses REQUIRED)
    target_include_directories(airplane_shooter PRIVATE ${CURSES_INCLUDE_DIR})
    target_link_libraries(airplane_shooter PRIVATE ${CURSES_LIBRARIES})
endif()