cmake_minimum_required(VERSION 3.18.4)

project(cgmesh-cli)

# Ligne de commande de cgmesh : conversion de modeles 3D et inventaire d'un
# fichier, rapport JSON en sortie. Le serveur MCP de mcp/ l'appelle.
add_executable(cgmesh-cli main.cpp)
target_link_libraries(cgmesh-cli PRIVATE cgmesh)
if (WIN32)
    # Arguments relus en UTF-16 (CommandLineToArgvW).
    target_link_libraries(cgmesh-cli PRIVATE shell32)
    # Le manifeste de sinaia : chemins etroits lus en UTF-8 par fopen et std::filesystem.
    target_sources(cgmesh-cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../sinaia/sinaia.manifest)
endif()

# Bibliotheques que cgmesh importe : copiees a cote de l'exe pour qu'il demarre
# hors de l'arbre de build (memes blocs que test/CMakeLists.txt).
if (WIN32 AND ENABLE_OPENNURBS)
    add_custom_command(TARGET cgmesh-cli POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_OPENNURBS}/lib/vc14x_x64/OpenNURBS.dll"
            "$<TARGET_FILE_DIR:cgmesh-cli>")
endif()
if (WIN32 AND ENABLE_LIB3MF)
    add_custom_command(TARGET cgmesh-cli POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_LIB3MF}/bin/lib3mf.dll"
            "$<TARGET_FILE_DIR:cgmesh-cli>")
endif()
if (WIN32 AND ENABLE_OCCT)
    add_custom_command(TARGET cgmesh-cli POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E ${CG_COPY_DIRECTORY}
            "${EXTERN_OCCT}/bin"
            "$<TARGET_FILE_DIR:cgmesh-cli>")
endif()
