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
    "09_Physics_SFML/Main.cpp"
    "09_Physics_SFML/PhysicsAppSettings.h"
    "09_Physics_SFML/PhysicsBench.cpp"
    "09_Physics_SFML/PhysicsBench.h"
    "09_Physics_SFML/PhysicsTest.cpp"
    "09_Physics_SFML/PhysicsTest.h"
    "09_Physics_SFML/PhysicsWindow.cpp"
    "09_Physics_SFML/PhysicsWindow.h"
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
    "09_Physics_SFML/BodyRenderer.cpp"
    "09_Physics_SFML/BodyRenderer.h"
)
source_group("Rendu" FILES ${Rendu})

set(Simulation
    "09_Physics_SFML/CollisionDetector.cpp"
    "09_Physics_SFML/CollisionDetector.h"
    "09_Physics_SFML/ContactSolver.cpp"
    "09_Physics_SFML/ContactSolver.h"
    "09_Physics_SFML/MaterialLibrary.cpp"
    "09_Physics_SFML/MaterialLibrary.h"
    "09_Physics_SFML/PhysicsTypes.h"
    "09_Physics_SFML/PhysicsWorld.cpp"
    "09_Physics_SFML/PhysicsWorld.h"
)
source_group("Simulation" FILES ${Simulation})

# ==============================================================================
# 2. Création de l'exécutable
# ==============================================================================
set(TARGET_NAME 09_Physics_SFML)
add_executable(${TARGET_NAME} ${Application} ${Common} ${Rendu} ${Simulation})

# ==============================================================================
# 3. Configuration de SFML
# ==============================================================================
set(SFML_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/SFML")

target_include_directories(09_Physics_SFML PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/09_Physics_SFML"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common"
    "${SFML_DIR}/include"
)

target_link_libraries(09_Physics_SFML PRIVATE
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
