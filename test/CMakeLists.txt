cmake_minimum_required(VERSION 3.18.4)
include(GoogleTest)

project(TU)

# Options
if ( ENABLE_COVERAGE )
	set(CMAKE_CXX_FLAGS "-g -O0 -Wall -W -Wshadow -Wunused-variable -Wunused-parameter -Wunused-function -Wunused -Wno-system-headers -Wno-deprecated -Woverloaded-virtual -Wwrite-strings -Wno-pointer-to-int-cast -fprofile-instr-generate -fcoverage-mapping")
endif ()

file(GLOB SRC_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/*.cpp)
file(GLOB HEADER_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/*.h)

add_executable(${PROJECT_NAME} ${HEADER_FILES} ${SRC_FILES})

# Emplacement d'OpenSCAD connu de la configuration : dernier recours de
# tu_cgmesh_import_scad.cpp, dont les cas OpenSCAD sont sautes s'il manque.
if (EXTERN_OPENSCAD_CMAKE_PATH)
    target_compile_definitions(${PROJECT_NAME} PRIVATE CG_TEST_OPENSCAD_HINT="${EXTERN_OPENSCAD_CMAKE_PATH}")
endif ()

# Racine du depot pour le SEUL test qui lit les inclusions de src/cgarchi. Posee
# sur ce fichier et non sur la cible : elle ne recompile rien d'autre.
set_source_files_properties(${PROJECT_SOURCE_DIR}/tu_cgarchi_classical_material_palettes.cpp PROPERTIES
    COMPILE_DEFINITIONS "CG_TEST_SOURCE_DIR=\"${CMAKE_SOURCE_DIR}\"")

# zlib pour le SEUL test qui inclut nbt.h en direct.
#
# ${ZLIB_DIR} est PRIVATE sur la cible cgmesh : nbt.h inclut zlib.h, et l'exposer
# en PUBLIC mettait les en-tetes zlib sur le chemin d'inclusion des 43
# consommateurs du parapluie hors module. tu_cgmesh_nbt.cpp est le seul a en avoir
# reellement besoin, il le demande donc pour lui-meme.
if (ENABLE_ZLIB AND WIN32)
    target_include_directories(${PROJECT_NAME} PRIVATE ${ZLIB_DIR})
elseif (ENABLE_ZLIB)
    find_package(ZLIB REQUIRED)
    target_include_directories(${PROJECT_NAME} PRIVATE ${ZLIB_INCLUDE_DIRS})
endif ()

# ---------------------------------------------------------------------------
# Commande de copie de repertoire
# ---------------------------------------------------------------------------
# La copie POST_BUILD passe par CG_COPY_DIRECTORY, defini par le CMakeLists
# racine : copy_directory reecrit systematiquement et bute sur un verrou.

# ---------------------------------------------------------------------------
# Repertoire de travail des tests
# ---------------------------------------------------------------------------
# Les tests ecrivent leurs sorties via des noms relatifs NUS ("shapes_cube.obj",
# "img_quant_wu.ppm", ... : 52 noms, plus ~155 SVG produits par les L-systemes) et
# lisent leurs entrees via "./test/data/..." (63 sites). Entrees et sorties
# partagent donc le meme repertoire courant, et aucun code de test ne le choisit :
# il est herite du lanceur. D'ou un repertoire DEDIE, sous lequel test/data est
# copie et dans lequel les sorties sont confinees -- sans lui elles se deversent
# dans le repertoire courant du lanceur, soit la racine du depot quand TU est
# lance a la main ou par coverage.sh. Il est sous build*/, donc ignore par git.
#
# Ce repertoire est impose A LA FOIS a ctest et au debogueur : les deux voies
# d'execution doivent viser le meme endroit, faute de quoi les tests lisant
# test/data passent dans l'une et echouent dans l'autre.
#
# Il est INDEPENDANT DE LA CONFIGURATION, donc exempt d'expression de generateur :
# Visual Studio en mode "Ouvrir un dossier" lit VS_DEBUGGER_WORKING_DIRECTORY via
# le CMake File API, qui expose la valeur brute sans l'evaluer. Une expression de
# generateur y arriverait litteralement et le debogage echouerait sur un
# repertoire de travail invalide.
#
# Consequence : Debug et Release partagent ce repertoire. La copie de test/data y
# est idempotente ; en revanche les sorties de test portent les memes noms d'une
# configuration a l'autre, donc ne pas executer les deux suites simultanement.
#
# Le chargement des DLL n'est pas concerne : Windows cherche les DLL dans le
# dossier de l'exe -- lui par configuration -- et non dans le repertoire courant.
set(TU_RUN_DIR "${CMAKE_CURRENT_BINARY_DIR}/test-run")

set_target_properties(${PROJECT_NAME} PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${TU_RUN_DIR}"
)

# Cree sans condition : c'est le repertoire de travail annonce a ctest, il doit
# exister meme si le depot n'embarque pas de test/data.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${TU_RUN_DIR}"
    COMMENT "Preparing test working directory ${TU_RUN_DIR}"
)

# La copie ajoute et remplace, elle n'efface rien. Le repertoire des documents
# figes du temple dorique est donc supprime avant elle : un test y exige exactement
# les fichiers du depot (test/data/cgarchi_doric_temple_documents/README.md).
if(EXISTS "${CMAKE_SOURCE_DIR}/test/data")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf
            "${TU_RUN_DIR}/test/data/cgarchi_doric_temple_documents"
        COMMAND ${CMAKE_COMMAND} -E ${CG_COPY_DIRECTORY}
            "${CMAKE_SOURCE_DIR}/test/data"
            "${TU_RUN_DIR}/test/data"
        COMMENT "Copying test/data to ${TU_RUN_DIR}/test/data"
    )
endif()

# Schemas JSON de cgarchi, lus par les tests gothiques. Copies sous le MEME chemin
# relatif que dans le depot ("./src/cgarchi/schemas/..."), comme test/data : un
# test les lit alors de la meme facon depuis TU_RUN_DIR ou depuis la racine.
if(EXISTS "${CMAKE_SOURCE_DIR}/src/cgarchi/schemas")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E ${CG_COPY_DIRECTORY}
            "${CMAKE_SOURCE_DIR}/src/cgarchi/schemas"
            "${TU_RUN_DIR}/src/cgarchi/schemas"
        COMMENT "Copying src/cgarchi/schemas to ${TU_RUN_DIR}/src/cgarchi/schemas"
    )
endif()

if (UNIX AND ENABLE_OPENNURBS)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_OPENNURBS}/lib/linux_x64/libOpenNURBS.so"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying libOpenNURBS.so to $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

if (WIN32 AND ENABLE_OPENNURBS)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_OPENNURBS}/lib/vc14x_x64/OpenNURBS.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying OpenNURBS.dll to $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# lib3mf est liee en IMPLICITE : le .dll doit etre trouvable au lancement, sinon
# TU.exe ne demarre meme pas (l'erreur precede tout code de test).
if (WIN32 AND ENABLE_LIB3MF)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_LIB3MF}/bin/lib3mf.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying lib3mf.dll to $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# Linux : on copie "lib3mf.so.2" et NON "lib3mf.so".
#
# Le SONAME de la bibliotheque est `lib3mf.so.2` (lu dans l'ELF) : c'est ce nom
# que ld.so cherche a l'execution. `lib3mf.so` n'est que le lien de
# developpement utilise a l'edition de liens ; le copier seul ne servirait a
# rien. copy_if_different suit le lien symbolique et depose un fichier reel sous
# le bon nom.
#
# Ce qui resout REELLEMENT la dependance pendant ctest, c'est le RPATH de build :
# cgmesh liant ${EXTERN_LIB3MF}/lib/lib3mf.so par chemin absolu, CMake ajoute ce
# repertoire au RPATH de TU. Cette copie double la garantie et aligne le bloc sur
# celui d'openNURBS ci-dessus ; elle sert des que le binaire est execute hors de
# l'arbre de build.
if (UNIX AND ENABLE_LIB3MF)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_LIB3MF}/lib/lib3mf.so.2"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying lib3mf.so.2 to $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# OCCT ships ~48 interdependent DLLs; copy the whole bin/ folder next to
# the test exe so STEP-loading tests can resolve TKernel.dll & friends
# without polluting PATH. The copy is skipped file by file once the
# destination matches, so a settled tree writes nothing here.
if (WIN32 AND ENABLE_OCCT)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E ${CG_COPY_DIRECTORY}
            "${EXTERN_OCCT}/bin"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying OCCT DLLs to $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# cgmesh importe onnxruntime.dll sous ENABLE_ONNX -> l'exe de test en a besoin.
if (WIN32 AND ENABLE_ONNX)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXTERN_ONNXRUNTIME}/lib/onnxruntime.dll"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying onnxruntime.dll to $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# ---------------------------------------------------------------------------
# googletest : copie versionnee sous extern/ (FORK.md), sur toutes les plateformes
# ---------------------------------------------------------------------------
# Construit avec les options de ce repertoire : sanitizers (add_compile_options
# racine) et drapeaux de couverture (CMAKE_CXX_FLAGS ci-dessus) s'y appliquent
# comme au reste de TU. Les warnings /W4 et -Wall -Wextra du depot sont poses par
# cible et n'atteignent pas gtest, dont les en-tetes sont exposes en SYSTEM.
#
# gtest_force_shared_crt : gtest remplace /MD par /MT dans les CMAKE_<LANG>_FLAGS*
# quand l'option est OFF. Avec CMP0091 a NEW (cmake_minimum_required racine >= 3.15),
# le CRT vient de CMAKE_MSVC_RUNTIME_LIBRARY et ces drapeaux ne contiennent pas /MD :
# le remplacement est alors sans effet. L'option garde gtest en /MD, comme le
# depot, si /MD y est un jour ecrit a la main.
#
# EXCLUDE_FROM_ALL : seules les cibles liees ci-dessous sont construites. gmock
# reste disponible (GTest::gmock) pour un test qui en aurait besoin. Pas de
# GTest::gmock_main a cote de GTest::gtest_main : chacun fournit main, et sous
# MSVC gmock_main embarque en plus sa propre copie de gtest.
set(GOOGLETEST_DIR "${CMAKE_SOURCE_DIR}/extern/googletest-1.15.2" CACHE PATH "Path to the vendored googletest source tree.")
if (NOT EXISTS "${GOOGLETEST_DIR}/googletest/include/gtest/gtest.h")
    message(FATAL_ERROR "gtest.h introuvable sous ${GOOGLETEST_DIR}/googletest/include")
endif ()
# Ancienne source de googletest sous Windows. Ignoree, mais signalee : un preset
# qui la renseigne encore croirait sinon que sa copie est celle qui est construite.
if (EXTERN_GOOGLETEST)
    message(WARNING "EXTERN_GOOGLETEST (${EXTERN_GOOGLETEST}) est ignore : googletest est construit depuis ${GOOGLETEST_DIR}. Retirer la variable du preset.")
endif ()
set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
add_subdirectory(${GOOGLETEST_DIR} ${CMAKE_BINARY_DIR}/extern/googletest EXCLUDE_FROM_ALL)
target_link_libraries(${PROJECT_NAME} GTest::gtest_main)

# WORKING_DIRECTORY explicite : sans lui, ctest utilise CMAKE_CURRENT_BINARY_DIR,
# le parent de TU_RUN_DIR, ou test/data n'est pas copie (cf. TU_RUN_DIR ci-dessus).
#
# DISCOVERY_TIMEOUT : la decouverte lance TU.exe juste apres que les commandes
# POST_BUILD ci-dessus ont depose ~50 DLL (OCCT, OpenNURBS, lib3mf) a cote de
# l'executable. A froid, leur chargement depasse les 5 s du defaut et la
# decouverte echoue sur un timeout, sans sortie. A chaud le listage prend ~2 s :
# la marge du defaut est trop mince, celle-ci ne coute rien quand tout va bien.
gtest_discover_tests(${PROJECT_NAME}
    WORKING_DIRECTORY "${TU_RUN_DIR}"
    DISCOVERY_TIMEOUT 60
)
# Label `slow` (slow_tests.cmake) : les tests decouverts n'existent qu'a l'execution de CTest,
# d'ou un fichier inclus apres celui de gtest_discover_tests.
set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${PROJECT_SOURCE_DIR}/slow_tests.cmake")

# ---------------------------------------------------------------------------
# TU_faults : tests d'injection de defauts
# ---------------------------------------------------------------------------
# Les sources de test/faults/ remplacent l'operator new GLOBAL de leur programme
# (compte et echec d'allocation arme par thread, thread_allocations.h) : elles ne
# peuvent pas vivre dans TU, ou le remplacement s'appliquerait aux 2 000 tests. Le GLOB de TU n'est pas
# recursif, il ne les ramasse donc pas.
#
# Pas de TU_faults sous CG_ENABLE_SANITIZERS : un operator new remplace par
# malloc / free retire a ASan ses controles alloc-dealloc-mismatch et
# new-delete-type-mismatch, et l'echec d'allocation injecte n'est pas ce que ce
# job cherche. La garde d'export est verifiee par les configurations sans
# sanitizers (job ci-linux, builds locaux).
if (NOT CG_ENABLE_SANITIZERS)
    file(GLOB FAULT_SRC_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/faults/*.cpp)
    add_executable(TU_faults ${FAULT_SRC_FILES})
    target_link_libraries(TU_faults cgmath cgimg cgmesh cgarchi cggraph cggraph_nodes GTest::gtest_main)
    # Sous Windows, TU_faults charge les DLL d'OpenNURBS, lib3mf et OCCT des son
    # lancement, y compris pour la decouverte de ses tests, qui s'execute a son
    # POST_BUILD. Ces DLL sont deposees par les POST_BUILD de TU, dans le meme
    # repertoire de sortie : TU doit donc etre construit avant TU_faults.
    if (WIN32)
        add_dependencies(TU_faults TU)
    endif ()
    gtest_discover_tests(TU_faults DISCOVERY_TIMEOUT 60)
endif ()

# ---------------------------------------------------------------------------
# TU_glutess_main_probe : cgmesh ne fournit pas de main
# ---------------------------------------------------------------------------
# Lie a cgmesh AVANT GTest::gtest_main : une bibliotheque placee devant
# gtest_main qui definirait main le fournirait a sa place. CTest juge sur la
# ligne de resultat de gtest, pas sur le code de sortie ; un rapport de
# sanitizer le fait echouer meme si cette ligne est presente. Construit aussi
# sous sanitizers.
add_executable(TU_glutess_main_probe ${PROJECT_SOURCE_DIR}/link/tu_glutess_main_probe.cpp)
target_link_libraries(TU_glutess_main_probe cgmesh GTest::gtest_main)
add_test(NAME TU_glutess_main_probe COMMAND TU_glutess_main_probe)
set_tests_properties(TU_glutess_main_probe PROPERTIES
    PASS_REGULAR_EXPRESSION "\\[  PASSED  \\] 1 test\\."
    FAIL_REGULAR_EXPRESSION "AddressSanitizer|runtime error")

target_link_libraries(${PROJECT_NAME} cgmath cgimg cgmesh cgarchi cgarchi_stone_textures cgarchi_romanesque_textures cggraph cggraph_nodes cggraph_ui)
if ( WIN32 )
    target_link_libraries(${PROJECT_NAME} cgnet)
endif ()

# cgre : la cible n'existe que sous ENABLE_CGRE (voir le CMakeLists racine), que
# ENABLE_SINAIA implique et que le preset ci-linux active. Le module se batit sur
# les deux plateformes : le chargeur WGL est isole sous WIN32, le reste est
# portable.
#
# Le fichier de test est ramasse par le file(GLOB) ci-dessus quelle que soit la
# plateforme : c'est CG_HAS_CGRE qui le vide sur les configurations sans cgre.
# Sans cette definition, il ne compile a rien.
if ( TARGET cgre )
    target_link_libraries(${PROJECT_NAME} cgre)
    target_compile_definitions(${PROJECT_NAME} PRIVATE CG_HAS_CGRE)
endif ()
if ( ENABLE_COVERAGE )
    if ( UNIX )
        target_link_libraries(${PROJECT_NAME} pthread gcov)
    endif ()
endif ()
