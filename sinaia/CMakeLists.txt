cmake_minimum_required(VERSION 3.20)
project(sinaia)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_VERBOSE_MAKEFILE 1)
set(APP_VERSION_MAJOR 1)
set(APP_VERSION_MINOR 0)

set(APP_TARGET sinaia)

# Panneau « Treatments » (Smoothing / Subdivision / Normals / Curvature /
# Decimation). ON par defaut : desactiver ne retire QUE le rattachement du dock
# a l'AUI, les widgets restent construits.
#
# Ce compromis est volontaire : m_pTreatmentsNotebook, m_pCurvaturePanel et
# m_pDecimationPanel sont references depuis ~47 endroits de SinaiaFrame.cpp.
# Garder tout ce code sous #ifdef imposerait autant de points de garde et deux
# configurations a maintenir compilables -- pour un gain de taille negligeable,
# et sans aucun test pour couvrir l'une ou l'autre.
option(ENABLE_SINAIA_TREATMENTS "Afficher le panneau Treatments dans sinaia." ON)

include_directories(${PROJECT_SOURCE_DIR})
include_directories(../src/cgre)

set(srcs
        AmbientOcclusionJob.cpp
        CurvaturePanel.cpp
        CuttingMat.cpp
        DecimationPanel.cpp
        DrawingArea.cpp
        ExplorerSync.cpp
        Managers.cpp
        ModelFileLoader.cpp
        PropertyPanel.cpp
        RemoteConsole.cpp
        SettingsPanel.cpp
        ShortcutsDialog.cpp
        SinaiaApp.cpp
        SinaiaFrame.cpp
        ThumbnailService.cpp
        ViewPage.cpp
        wxOpenGLCanvas.cpp
        wxSizeReportCtrl.cpp
        )

add_executable(${APP_TARGET} WIN32 ${srcs})

# Icone de l'executable. Le .rc est compile par MSVC sans regle a ecrire ;
# il suffit qu'il figure parmi les sources de la cible.
#
# C'est ce qui donne son icone au fichier dans l'Explorateur ET au raccourci
# EPINGLE dans la barre des taches -- deux contextes ou la fenetre n'existe
# pas, donc ou le SetIcon de l'execution ne peut rien. Sans cette ressource,
# Windows y affiche l'icone generique des executables.
if (WIN32)
    target_sources(${APP_TARGET} PRIVATE sinaia.rc)
    # Fusionne par l'editeur de liens : chemins etroits lus en UTF-8.
    target_sources(${APP_TARGET} PRIVATE sinaia.manifest)
endif()

if (ENABLE_SINAIA_TREATMENTS)
    target_compile_definitions(${APP_TARGET} PRIVATE CG_SINAIA_TREATMENTS)
endif()

# Base de coupe : l'asset (OBJ + MTL + PNG) est cherche d'abord a cote de
# l'executable, ou le POST_BUILD plus bas le copie. Ce chemin-ci est le REPLI,
# pour une execution dont le repertoire de sortie n'a pas recu la copie.
target_compile_definitions(${APP_TARGET} PRIVATE SINAIA_ASSETS_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(${APP_TARGET} cgimg cgmath cgmesh cgnet cgre)

# Generateur de vignettes du panneau "Files" : un processus a part, que sinaia
# lance (ThumbnailService.cpp) et cherche A COTE de son propre executable. Les deux
# cibles sont dans le meme repertoire CMake, donc dans le meme dossier de sortie, et
# partagent les DLL copiees plus bas. Sans wxWidgets.
add_executable(sinaia_thumbnailer thumbnailer/main.cpp)
target_link_libraries(sinaia_thumbnailer cgimg cgmath cgmesh)
add_dependencies(${APP_TARGET} sinaia_thumbnailer)

# opengl
find_package(OpenGL REQUIRED)
include_directories(${OPENGL_INCLUDE_DIRS})

# wxWidgets
set(wxWidgets_ROOT_DIR ${EXTERN_WXWIDGETS})

find_package(wxWidgets REQUIRED COMPONENTS core base aui html gl propgrid)
if(wxWidgets_USE_FILE) # not defined in CONFIG mode
    include(${wxWidgets_USE_FILE})
endif()
target_link_libraries(${APP_TARGET} ${wxWidgets_LIBRARIES})
target_include_directories(${APP_TARGET} PRIVATE ${wxWidgets_INCLUDE_DIRS})

target_link_libraries(
        ${APP_TARGET}
        ${OPENGL_LIBRARIES}
)

# Copy wxWidgets DLLs next to the executable
if(WIN32)
    # Use the discovered library directory for DLLs.
    # The names are constructed to include 'd' for Debug config if needed.
    set(WX_DLL_INSTALL_DIR "${wxWidgets_LIB_DIR}") 

    set(WX_DLL_NAMES
            wxmsw332u$<IF:$<CONFIG:Debug>,d,>_core_vc14x_x64
            wxbase332u$<IF:$<CONFIG:Debug>,d,>_vc14x_x64
            wxmsw332u$<IF:$<CONFIG:Debug>,d,>_aui_vc14x_x64
            wxmsw332u$<IF:$<CONFIG:Debug>,d,>_html_vc14x_x64
            wxmsw332u$<IF:$<CONFIG:Debug>,d,>_gl_vc14x_x64
            wxmsw332u$<IF:$<CONFIG:Debug>,d,>_propgrid_vc14x_x64)
    foreach(DLL_NAME ${WX_DLL_NAMES})
        add_custom_command(TARGET ${APP_TARGET} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${WX_DLL_INSTALL_DIR}/${DLL_NAME}.dll"
                "$<TARGET_FILE_DIR:${APP_TARGET}>")
        endforeach()

    if (ENABLE_OPENNURBS)
        add_custom_command(TARGET ${APP_TARGET} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${EXTERN_OPENNURBS}/lib/vc14x_x64/OpenNURBS.dll"
                "$<TARGET_FILE_DIR:${APP_TARGET}>")
    endif()

    if (ENABLE_LIB3MF)
        add_custom_command(TARGET ${APP_TARGET} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${EXTERN_LIB3MF}/bin/lib3mf.dll"
                "$<TARGET_FILE_DIR:${APP_TARGET}>")
    endif()

    # OCCT ships ~48 interdependent DLLs (TKernel + dependencies). Copy
    # the whole bin/ folder so STEP loading via Mesh::load → import_step
    # finds TKernel.dll etc. at runtime.
    if (ENABLE_OCCT)
        add_custom_command(TARGET ${APP_TARGET} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E ${CG_COPY_DIRECTORY}
                "${EXTERN_OCCT}/bin"
                "$<TARGET_FILE_DIR:${APP_TARGET}>"
                COMMENT "Copying OCCT DLLs to $<TARGET_FILE_DIR:${APP_TARGET}>")
    endif()
endif()

# Base de coupe : les trois fichiers LUS A L'EXECUTION, copies a cote de
# l'executable. Nommes un par un, et non par copie du repertoire : celui-ci
# contient aussi base_coupe_texture.py, l'outil qui a GENERE l'asset. Un script
# de developpement livre avec l'application est du bruit, et il donnerait a
# croire qu'elle en depend.
add_custom_command(TARGET ${APP_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${APP_TARGET}>/base_de_coupe"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${PROJECT_SOURCE_DIR}/base_de_coupe/base_de_coupe.obj"
        "${PROJECT_SOURCE_DIR}/base_de_coupe/base_de_coupe.mtl"
        "${PROJECT_SOURCE_DIR}/base_de_coupe/base_de_coupe.png"
        "$<TARGET_FILE_DIR:${APP_TARGET}>/base_de_coupe"
        COMMENT "Copying base_de_coupe assets to $<TARGET_FILE_DIR:${APP_TARGET}>")

if (UNIX AND ENABLE_OPENNURBS)
     add_custom_command(TARGET ${APP_TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_OPENNURBS}/lib/linux_x64/libOpenNURBS.so"
            "$<TARGET_FILE_DIR:${APP_TARGET}>")
endif()