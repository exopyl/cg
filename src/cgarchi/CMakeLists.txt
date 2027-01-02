cmake_minimum_required(VERSION 3.18.4)

project(libcgarchi)

# Architecture gothique : remplage parametrique, region de pierre, fusion des
# barres de moulure, formes parametriques gothiques et leur serialisation.
# Architecture classique : les cinq ordres de Vignole et des autres auteurs
# (classical_*).
# Toutes les sources se compilent aussi sous Emscripten (maker lie cette cible) :
# aucune n'est reservee au natif.
file(GLOB SRC_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/*.cpp)
file(GLOB HEADER_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/*.h)

add_library(cgarchi STATIC ${HEADER_FILES} ${SRC_FILES})

# Donnees des cinq ordres, une par source (Vignole, Vitruve, Serlio, Palladio,
# Scamozzi), embarquees dans le binaire : les formes du catalogue parametrique ne
# lisent aucun fichier (parametric_catalog.h). Chaque JSON est la copie a
# l'identique de la source documentaire (fins de ligne LF, .gitattributes) ; la
# source C++ qui le porte est regeneree quand il change. Liste explicite : cle
# de la source (prefixe du fichier), puis fonction qui rend ses octets
# (classical_orders_data.h) ; le repartiteur ClassicalOrdersJson (OrderSource)
# est ecrit a la main (classical_orders.cpp).
set(CGARCHI_ORDER_SOURCES
    vignole  VignoleOrdersJson
    vitruve  VitruveOrdersJson
    serlio   SerlioOrdersJson
    palladio PalladioOrdersJson
    scamozzi ScamozziOrdersJson)
while(CGARCHI_ORDER_SOURCES)
    list(POP_FRONT CGARCHI_ORDER_SOURCES orderSource orderFunction)
    set(ordersJson "${PROJECT_SOURCE_DIR}/data/${orderSource}_cinq_ordres.json")
    set(ordersCpp  "${CMAKE_CURRENT_BINARY_DIR}/generated/classical_orders_data_${orderSource}.cpp")
    add_custom_command(
        OUTPUT  "${ordersCpp}"
        COMMAND ${CMAKE_COMMAND}
                -DINPUT=${ordersJson}
                -DOUTPUT=${ordersCpp}
                -DNAMESPACE=cgarchi
                -DFUNCTION=${orderFunction}
                -DHEADER=cgarchi/classical_orders_data.h
                -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
        DEPENDS "${ordersJson}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
        COMMENT "Embedding data/${orderSource}_cinq_ordres.json"
        VERBATIM)
    target_sources(cgarchi PRIVATE "${ordersCpp}")
endwhile()

# Grammaire du temple dorique en langage .grammar (doric-temple/v2,
# shape_grammar_temple.h) : le texte reste la source lisible, embarque tel quel
# (fins de ligne LF, .gitattributes).
set(CGARCHI_DORIC_TEMPLE_GRAMMAR_V2     "${PROJECT_SOURCE_DIR}/data/grammar_doric_temple.grammar")
set(CGARCHI_DORIC_TEMPLE_GRAMMAR_V2_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_doric_temple_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_DORIC_TEMPLE_GRAMMAR_V2_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_DORIC_TEMPLE_GRAMMAR_V2}
            -DOUTPUT=${CGARCHI_DORIC_TEMPLE_GRAMMAR_V2_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=DoricTempleGrammarV2Text
            -DHEADER=cgarchi/shape_grammar_temple.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_DORIC_TEMPLE_GRAMMAR_V2}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_doric_temple.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_DORIC_TEMPLE_GRAMMAR_V2_CPP}")

# Grammaire de la colonne des cinq ordres en langage .grammar
# (colonne-cinq-ordres/v2, shape_grammar_column.h), embarquee de meme.
set(CGARCHI_COLUMN_ORDERS_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_column_orders.grammar")
set(CGARCHI_COLUMN_ORDERS_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_column_orders_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_COLUMN_ORDERS_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_COLUMN_ORDERS_GRAMMAR}
            -DOUTPUT=${CGARCHI_COLUMN_ORDERS_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=ColumnOrdersGrammarText
            -DHEADER=cgarchi/shape_grammar_column.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_COLUMN_ORDERS_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_column_orders.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_COLUMN_ORDERS_GRAMMAR_CPP}")

# Grammaire de la rose a roue en langage .grammar (rose-roue/v2,
# shape_grammar_rose.h), embarquee de meme.
set(CGARCHI_ROSE_WHEEL_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_rose_wheel.grammar")
set(CGARCHI_ROSE_WHEEL_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_rose_wheel_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROSE_WHEEL_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROSE_WHEEL_GRAMMAR}
            -DOUTPUT=${CGARCHI_ROSE_WHEEL_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RoseWheelGrammarText
            -DHEADER=cgarchi/shape_grammar_rose.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROSE_WHEEL_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_rose_wheel.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROSE_WHEEL_GRAMMAR_CPP}")

# Grammaire de la rose a zones en langage .grammar (rose-zones/v2,
# shape_grammar_rose.h), embarquee de meme.
set(CGARCHI_ROSE_ZONES_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_rose_zones.grammar")
set(CGARCHI_ROSE_ZONES_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_rose_zones_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROSE_ZONES_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROSE_ZONES_GRAMMAR}
            -DOUTPUT=${CGARCHI_ROSE_ZONES_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RoseZonesGrammarText
            -DHEADER=cgarchi/shape_grammar_rose.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROSE_ZONES_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_rose_zones.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROSE_ZONES_GRAMMAR_CPP}")

# Grammaire de la tholos en langage .grammar (tholos/v2,
# shape_grammar_tholos.h), embarquee de meme.
set(CGARCHI_THOLOS_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_tholos.grammar")
set(CGARCHI_THOLOS_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_tholos_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_THOLOS_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_THOLOS_GRAMMAR}
            -DOUTPUT=${CGARCHI_THOLOS_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=TholosGrammarText
            -DHEADER=cgarchi/shape_grammar_tholos.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_THOLOS_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_tholos.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_THOLOS_GRAMMAR_CPP}")

# Grammaire de la petite eglise romane en langage .grammar
# (romanesque-church/v2, shape_grammar_roman.h), embarquee de meme.
set(CGARCHI_ROMANESQUE_CHURCH_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_romanesque_church.grammar")
set(CGARCHI_ROMANESQUE_CHURCH_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_romanesque_church_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROMANESQUE_CHURCH_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROMANESQUE_CHURCH_GRAMMAR}
            -DOUTPUT=${CGARCHI_ROMANESQUE_CHURCH_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RomanesqueChurchGrammarText
            -DHEADER=cgarchi/shape_grammar_roman.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROMANESQUE_CHURCH_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_romanesque_church.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROMANESQUE_CHURCH_GRAMMAR_CPP}")

# Grammaire de la basilique romane charpentee en langage .grammar
# (romanesque-basilica/v2, shape_grammar_roman.h), embarquee de meme.
set(CGARCHI_ROMANESQUE_BASILICA_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_romanesque_basilica.grammar")
set(CGARCHI_ROMANESQUE_BASILICA_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_romanesque_basilica_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROMANESQUE_BASILICA_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROMANESQUE_BASILICA_GRAMMAR}
            -DOUTPUT=${CGARCHI_ROMANESQUE_BASILICA_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RomanesqueBasilicaGrammarText
            -DHEADER=cgarchi/shape_grammar_roman.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROMANESQUE_BASILICA_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_romanesque_basilica.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROMANESQUE_BASILICA_GRAMMAR_CPP}")

# Grammaire de l'eglise romane a trois nefs voutees en langage .grammar
# (romanesque-vaulted/v2, shape_grammar_roman.h), embarquee de meme.
set(CGARCHI_ROMANESQUE_VAULTED_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_romanesque_vaulted.grammar")
set(CGARCHI_ROMANESQUE_VAULTED_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_romanesque_vaulted_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROMANESQUE_VAULTED_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROMANESQUE_VAULTED_GRAMMAR}
            -DOUTPUT=${CGARCHI_ROMANESQUE_VAULTED_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RomanesqueVaultedGrammarText
            -DHEADER=cgarchi/shape_grammar_roman.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROMANESQUE_VAULTED_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_romanesque_vaulted.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROMANESQUE_VAULTED_GRAMMAR_CPP}")

# Grammaire de l'eglise romane de Provence a nef unique en langage .grammar
# (romanesque-provence/v2, shape_grammar_roman.h), embarquee de meme.
set(CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_romanesque_provence.grammar")
set(CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_romanesque_provence_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR}
            -DOUTPUT=${CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RomanesqueProvenceGrammarText
            -DHEADER=cgarchi/shape_grammar_roman.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_romanesque_provence.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROMANESQUE_PROVENCE_GRAMMAR_CPP}")

# Grammaire de l'eglise gothique en langage .grammar
# (gothic-church/v2, shape_grammar_gothic.h), embarquee de meme.
set(CGARCHI_GOTHIC_CHURCH_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_gothic_church.grammar")
set(CGARCHI_GOTHIC_CHURCH_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_gothic_church_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_GOTHIC_CHURCH_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_GOTHIC_CHURCH_GRAMMAR}
            -DOUTPUT=${CGARCHI_GOTHIC_CHURCH_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=GothicChurchGrammarText
            -DHEADER=cgarchi/shape_grammar_gothic.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_GOTHIC_CHURCH_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_gothic_church.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_GOTHIC_CHURCH_GRAMMAR_CPP}")

# Grammaire de la petite eglise gothique en langage .grammar
# (gothic-small-church/v2, shape_grammar_gothic.h), embarquee de meme.
set(CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR     "${PROJECT_SOURCE_DIR}/data/grammar_gothic_small_church.grammar")
set(CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_gothic_small_church_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR}
            -DOUTPUT=${CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=GothicSmallChurchGrammarText
            -DHEADER=cgarchi/shape_grammar_gothic.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/grammar_gothic_small_church.grammar"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_GOTHIC_SMALL_CHURCH_GRAMMAR_CPP}")

# Prereglage `paris-ouest` de la rose a zones (shape_grammar_rose_preset.h),
# embarque de meme (fins de ligne LF, .gitattributes).
set(CGARCHI_ROSE_PRESET_PARIS_WEST     "${PROJECT_SOURCE_DIR}/data/rose_preset_paris_ouest.params")
set(CGARCHI_ROSE_PRESET_PARIS_WEST_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/shape_grammar_rose_preset_paris_west_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROSE_PRESET_PARIS_WEST_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROSE_PRESET_PARIS_WEST}
            -DOUTPUT=${CGARCHI_ROSE_PRESET_PARIS_WEST_CPP}
            -DNAMESPACE=cgarchi::shape_grammar
            -DFUNCTION=RoseParisWestPresetText
            -DHEADER=cgarchi/shape_grammar_rose_preset.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROSE_PRESET_PARIS_WEST}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/rose_preset_paris_ouest.params"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROSE_PRESET_PARIS_WEST_CPP}")

# Gabarits plans de la feuille d'acanthe ("cgarchi-acanthus-leaves/2"), embarques
# de meme. Le JSON est la sortie de data/acanthus_leaves_from_drawing.py sur
# data/acanthus_drawing.json : le script se lance a la main (--write, --check),
# jamais par la construction.
set(CGARCHI_ACANTHUS_JSON "${PROJECT_SOURCE_DIR}/data/acanthus_leaves.json")
set(CGARCHI_ACANTHUS_CPP  "${CMAKE_CURRENT_BINARY_DIR}/generated/acanthus_leaves_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ACANTHUS_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ACANTHUS_JSON}
            -DOUTPUT=${CGARCHI_ACANTHUS_CPP}
            -DNAMESPACE=cgarchi
            -DFUNCTION=AcanthusLeavesJson
            -DHEADER=cgarchi/classical_acanthus_template.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ACANTHUS_JSON}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/acanthus_leaves.json"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ACANTHUS_CPP}")

# Pierres des images `moellon` et `pierre_taillee` (romanesque_stones.h), produites par
# tools/make_romanesque_textures.py : le script se lance a la main, jamais par la construction.
set(CGARCHI_ROMANESQUE_STONES_JSON "${PROJECT_SOURCE_DIR}/data/romanesque_stones.json")
set(CGARCHI_ROMANESQUE_STONES_CPP  "${CMAKE_CURRENT_BINARY_DIR}/generated/romanesque_stones_data.cpp")
add_custom_command(
    OUTPUT  "${CGARCHI_ROMANESQUE_STONES_CPP}"
    COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CGARCHI_ROMANESQUE_STONES_JSON}
            -DOUTPUT=${CGARCHI_ROMANESQUE_STONES_CPP}
            -DNAMESPACE=cgarchi::romanesque
            -DFUNCTION=RomanesqueStonesJson
            -DHEADER=cgarchi/romanesque_stones.h
            -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    DEPENDS "${CGARCHI_ROMANESQUE_STONES_JSON}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
    COMMENT "Embedding data/romanesque_stones.json"
    VERBATIM)
target_sources(cgarchi PRIVATE "${CGARCHI_ROMANESQUE_STONES_CPP}")

# Documents des monuments ("monument/v25"), embarques de meme, un par monument,
# liste explicite : nom du JSON, puis fonction qui le rend
# (classical_monument_data.h). Chaque JSON est la sortie de
# data/<nom>_from_readme.py sur le README de l'utilisateur, hors du depot : le
# script se lance a la main, jamais par la construction.
set(CGARCHI_MONUMENTS
    temple_hephaistos TempleHephaistosJson
    temple_ares       TempleAresJson
    temple_parthenon  TempleParthenonJson)
while(CGARCHI_MONUMENTS)
    list(POP_FRONT CGARCHI_MONUMENTS monumentName monumentFunction)
    set(monumentJson "${PROJECT_SOURCE_DIR}/data/${monumentName}.json")
    set(monumentCpp  "${CMAKE_CURRENT_BINARY_DIR}/generated/${monumentName}_data.cpp")
    add_custom_command(
        OUTPUT  "${monumentCpp}"
        COMMAND ${CMAKE_COMMAND}
                -DINPUT=${monumentJson}
                -DOUTPUT=${monumentCpp}
                -DNAMESPACE=cgarchi
                -DFUNCTION=${monumentFunction}
                -DHEADER=cgarchi/classical_monument_data.h
                -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
        DEPENDS "${monumentJson}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
        COMMENT "Embedding data/${monumentName}.json"
        VERBATIM)
    target_sources(cgarchi PRIVATE "${monumentCpp}")
endwhile()

# Inclusions : `#include <cgarchi/x.h>` depuis partout, comme cgmath et cgimg.
# BUILD_INTERFACE seul : le module n'installe aucun en-tete.
target_include_directories(cgarchi PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)
target_compile_features(cgarchi PUBLIC cxx_std_17)

# Avertissements portes par la cible, sans -Werror : le niveau ne fuit pas vers
# les consommateurs (PRIVATE), et un compilateur plus recent ne casse pas le
# build sur un avertissement nouveau.
target_compile_options(cgarchi PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>)

# PUBLIC : les en-tetes de cgarchi exposent Mesh, Polygon2, Profile2D,
# ParameterizedMesh... Les en-tetes de cgmesh s'incluent par leur nom seul
# ("mesh.h"), via le repertoire PUBLIC de cgmesh.
#
# nlohmann/json et Clipper2 ne sont pas declares ici : ils arrivent par cgmesh,
# qui expose extern/ en PUBLIC SYSTEM et compile les sources de Clipper2. Les
# threads de la fusion parallele arrivent de meme (Threads::Threads, lie a
# cgmesh).
target_link_libraries(cgarchi PUBLIC cgmesh)

add_library(cg::cgarchi ALIAS cgarchi)

# Textures (textures/*.h), octets des PNG embarques de meme. Cibles a part, hors de
# la cible par defaut : cgarchi n'en porte rien, seul un programme qui lie l'une
# d'elles la construit et en paie les octets.
#
# cgarchi_add_textures(<cible> <en-tete et source, sans extension> <dossier des PNG>
#                      <nom du PNG> <fonction qui rend ses octets> ...)
function(cgarchi_add_textures target source folder)
    add_library(${target} STATIC EXCLUDE_FROM_ALL
        ${PROJECT_SOURCE_DIR}/textures/${source}.h
        ${PROJECT_SOURCE_DIR}/textures/${source}.cpp)
    set(textures ${ARGN})
    while(textures)
        list(POP_FRONT textures textureName textureFunction)
        set(texturePng "${PROJECT_SOURCE_DIR}/data/${folder}/${textureName}.png")
        set(textureCpp "${CMAKE_CURRENT_BINARY_DIR}/generated/texture_${textureName}.cpp")
        add_custom_command(
            OUTPUT  "${textureCpp}"
            COMMAND ${CMAKE_COMMAND}
                    -DINPUT=${texturePng}
                    -DOUTPUT=${textureCpp}
                    -DNAMESPACE=cgarchi
                    -DFUNCTION=${textureFunction}
                    -DHEADER=cgarchi/textures/${source}.h
                    -P "${PROJECT_SOURCE_DIR}/embed_file.cmake"
            DEPENDS "${texturePng}" "${PROJECT_SOURCE_DIR}/embed_file.cmake"
            COMMENT "Embedding data/${folder}/${textureName}.png"
            VERBATIM)
        target_sources(${target} PRIVATE "${textureCpp}")
    endwhile()
    target_link_libraries(${target} PUBLIC cgarchi)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
endfunction()

# Temple (cgarchi-cli, tests) : 2,8 Mo.
cgarchi_add_textures(cgarchi_stone_textures stone_textures textures
    marbre-pentelique PentelicMarblePng
    marbre-paros      ParianMarblePng
    pierre-piree      PiraeusStonePng)

# Eglise et basilique romanes (maker, cgarchi-cli, tests) : 1,5 Mo.
cgarchi_add_textures(cgarchi_romanesque_textures romanesque_textures textures_romanes
    moellon        RomanesqueRubblePng
    pierre_taillee RomanesqueCutStonePng
    enduit         RomanesquePlasterPng
    tuile          RomanesqueTilePng
    dallage        RomanesquePavingPng
    bois           RomanesqueTimberPng)

install(TARGETS cgarchi DESTINATION .)
