cmake_minimum_required(VERSION 3.16)
project(Projet09_Sujet3_Physique CXX)

# Standard C++ et dossiers virtuels Visual Studio
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# ==============================================================================
# 1. Fichiers sources
# ==============================================================================
set(Application
    "09_Physics_SFML/Application/Main.cpp"
    "09_Physics_SFML/Application/PhysicsAppSettings.h"
    "09_Physics_SFML/Application/PhysicsBench.cpp"
    "09_Physics_SFML/Application/PhysicsBench.h"
    "09_Physics_SFML/Application/PhysicsTest.cpp"
    "09_Physics_SFML/Application/PhysicsTest.h"
    "09_Physics_SFML/Application/PhysicsWindow.cpp"
    "09_Physics_SFML/Application/PhysicsWindow.h"
)
source_group("Application" FILES ${Application})

set(Common
    "Common/BenchReport.h"
    "Common/HardwareInfo.h"
    "Common/LaunchMenu.h"
    "Common/Profiler.h"
    "Common/ScreenCapture.h"
    "Common/SfmlHud.h"
    "Common/TraceRecorder.h"
    "Common/UniformGrid.h"
)
source_group("Common" FILES ${Common})

set(Rendu
    "09_Physics_SFML/Rendu/BodyRenderer.cpp"
    "09_Physics_SFML/Rendu/BodyRenderer.h"
)
source_group("Rendu" FILES ${Rendu})

set(Simulation
    "09_Physics_SFML/Simulation/CollisionDetector.cpp"
    "09_Physics_SFML/Simulation/CollisionDetector.h"
    "09_Physics_SFML/Simulation/ContactSolver.cpp"
    "09_Physics_SFML/Simulation/ContactSolver.h"
    "09_Physics_SFML/Simulation/MaterialLibrary.cpp"
    "09_Physics_SFML/Simulation/MaterialLibrary.h"
    "09_Physics_SFML/Simulation/PhysicsTypes.h"
    "09_Physics_SFML/Simulation/PhysicsWorld.cpp"
    "09_Physics_SFML/Simulation/PhysicsWorld.h"
)
source_group("Simulation" FILES ${Simulation})

# ==============================================================================
# 2. Création de l'exécutable
# ==============================================================================
set(TARGET_NAME 09_Physics_SFML)
add_executable(${TARGET_NAME} ${Application} ${Common} ${Rendu} ${Simulation})

# ==============================================================================
# 3. Configuration de SFML et des dossiers d'include
# ==============================================================================
set(SFML_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/SFML")

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/09_Physics_SFML"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common"
    "${SFML_DIR}/include"
)

target_link_libraries(${TARGET_NAME} PRIVATE
    debug "${SFML_DIR}/lib/sfml-graphics-d.lib"
    debug "${SFML_DIR}/lib/sfml-window-d.lib"
    debug "${SFML_DIR}/lib/sfml-system-d.lib"
    optimized "${SFML_DIR}/lib/sfml-graphics.lib"
    optimized "${SFML_DIR}/lib/sfml-window.lib"
    optimized "${SFML_DIR}/lib/sfml-system.lib"
)

# ==============================================================================
# 4. Copie automatique des DLLs SFML à côté de l'exécutable après compilation
# ==============================================================================
if(WIN32 AND EXISTS "${SFML_DIR}/bin")
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${SFML_DIR}/bin"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    )
endif()