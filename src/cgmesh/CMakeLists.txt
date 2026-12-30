cmake_minimum_required(VERSION 3.18.4)

project(libcgmesh)

file(GLOB HEADER_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/*.h)

if (EMSCRIPTEN)
    # WebAssembly (cible maker) : on ne compile QUE le sous-ensemble geometrie
    # utile au navigateur (surfaces parametriques, extrusion SVG, L-systemes,
    # maillage + tesselation). Les 120+ autres .cpp (raytracer, audio, bundle,
    # onnx, reconstruction, geodesic, io lourds...) sont hors perimetre maker et
    # ne sont pas portes vers emcc. Cf. maker/ANALYSE.md et cgwasm/CMakeLists.txt.
    set(SRC_FILES
        # maillage coeur
        ${PROJECT_SOURCE_DIR}/mesh.cpp
        ${PROJECT_SOURCE_DIR}/mesh_components.cpp
        ${PROJECT_SOURCE_DIR}/mesh_transform.cpp
        ${PROJECT_SOURCE_DIR}/mesh_triangulation.cpp
        ${PROJECT_SOURCE_DIR}/mesh_nm.cpp
        # OBLIGATOIRE bien que le navigateur ne raycaste pas : mesh.cpp appelle
        # GetIntersectionWithRayBruteForce() depuis Mesh::GetIntersectionWithRay.
        # L'omettre casse le lien WASM -- et emsdk etant absent de la machine de
        # developpement, rien ici ne le signalerait.
        ${PROJECT_SOURCE_DIR}/mesh_raycast.cpp
        # OBLIGATOIRE : Mesh::BuildCreaseRenderData (mesh.cpp) appelle
        # ComputeCreaseNormals.
        ${PROJECT_SOURCE_DIR}/mesh_crease_normals.cpp
        ${PROJECT_SOURCE_DIR}/normals.cpp
        ${PROJECT_SOURCE_DIR}/bounding_box.cpp
        ${PROJECT_SOURCE_DIR}/geometric_primitives.cpp
        ${PROJECT_SOURCE_DIR}/half_edge.cpp
        ${PROJECT_SOURCE_DIR}/mesh_half_edge.cpp
        ${PROJECT_SOURCE_DIR}/octree.cpp
        ${PROJECT_SOURCE_DIR}/chull.cpp
        ${PROJECT_SOURCE_DIR}/material.cpp
        ${PROJECT_SOURCE_DIR}/materials_manager.cpp
        # OBLIGATOIRES bien que maker n'importe aucun glTF : mesh_io_gltf.cpp
        # (declare plus bas, il ECRIT du GLB) appelle desormais
        # cgpbr::srgbToLinear, definie dans material_convert.cpp -- laquelle
        # instancie MaterialPbr, donc reclame la vtable portee par
        # material_pbr.cpp. Les omettre laisserait mesh_io_gltf.cpp compiler
        # sans LIER, et emsdk etant absent de la machine de developpement, rien
        # ici ne le signalerait.
        #
        # mesh_io_gltf_pbr.cpp reste EXCLU : la LECTURE d'un materiau glTF tire
        # tinygltf, et aucune unite de cette liste ne la reference.
        #
        # tangents.cpp reste EXCLU pour la meme raison : ses seuls appelants sont
        # vmeshes_io.cpp et mesh_io_max.cpp, exclus. mesh.cpp PORTE les tangentes mais ne
        # les CALCULE pas -- le calcul vit en fonctions libres, hors de Mesh.
        # Le jour ou une unite de cette liste appelle generateTangents, il faut
        # l'ajouter ici : elle compilerait sans LIER, et emsdk etant absent de
        # la machine de developpement, rien ici ne le signalerait.
        ${PROJECT_SOURCE_DIR}/material_pbr.cpp
        ${PROJECT_SOURCE_DIR}/material_convert.cpp
        # Serialisation OBJ (+MTL) : extraite de mesh_io.cpp precisement pour etre
        # compilable ici. mesh_io.cpp lui-meme reste EXCLU -- il depend de
        # mesh_io_3ds.h et mesh_io_rply.h, soit deux formats binaires entiers a
        # embarquer pour ecrire un fichier texte.
        ${PROJECT_SOURCE_DIR}/mesh_io_obj.cpp
        ${PROJECT_SOURCE_DIR}/mesh_io_stl_binary.cpp
        # Mesh::load / Mesh::save, restreints a l'OBJ. Ces deux membres vivent
        # dans mesh_io.cpp, qui reste exclu ; sans eux, tout consommateur WASM
        # qui charge ou enregistre un maillage ne LIE pas -- la compilation,
        # elle, passait deja.
        ${PROJECT_SOURCE_DIR}/mesh_io_wasm.cpp
        # Lecture FBX (ufbx) : sans VMeshesIO ni stb_image, les images passent
        # par cgimg. ufbx.c lui-meme est ajoute plus bas, pour les deux cibles.
        ${PROJECT_SOURCE_DIR}/mesh_io_fbx.cpp
        # Lissage laplacien et decimation QEM : deux algorithmes que la cible
        # WASM appelle desormais. bvh.cpp accompagne simplification.cpp, qui
        # l'inclut.
        ${PROJECT_SOURCE_DIR}/smoothing_laplacian.cpp
        ${PROJECT_SOURCE_DIR}/simplification.cpp
        ${PROJECT_SOURCE_DIR}/bvh.cpp
        # Occlusion ambiante par sommet : ne depend que de Mesh, BVH et Context.
        ${PROJECT_SOURCE_DIR}/vertex_ambient_occlusion.cpp
        # Validateur de maillage : sans dependance hors mesh.h, disponible pour
        # controler un maillage avant export.
        ${PROJECT_SOURCE_DIR}/mesh_validation.cpp
        ${PROJECT_SOURCE_DIR}/contour_validation.cpp   # validateur de contours 2D, meme role avant extrusion
        # Validateur de fabrication (impression resine) : region 2D + echelle.
        # Requiert contour_ops.cpp, declare plus bas.
        ${PROJECT_SOURCE_DIR}/print_validation.cpp
        ${PROJECT_SOURCE_DIR}/print_validation_json.cpp   # print-constraints/v1, print-report/v1 (nlohmann)
        # Conteneur ZIP generique : livre l'OBJ et son .mtl en un seul fichier, et
        # porte le 3MF. Aucune dependance : deflate.cpp comprime sans zlib.
        ${PROJECT_SOURCE_DIR}/zip_manager.cpp
        ${PROJECT_SOURCE_DIR}/deflate.cpp
        ${PROJECT_SOURCE_DIR}/mesh_io_3mf.cpp
        # Ecrivain GLB (glTF binaire) + l'unite qui porte l'implementation de
        # tinygltf. vmeshes_io.cpp, qui la portait, reste EXCLU d'ici : il tire le
        # lecteur 3DS, stb_image et windows.h. Sans tinygltf_impl.cpp, mesh_io_gltf
        # compilerait et ne LIERAIT pas.
        ${PROJECT_SOURCE_DIR}/tinygltf_impl.cpp
        ${PROJECT_SOURCE_DIR}/mesh_io_gltf.cpp
        # OBLIGATOIRE : mesh_io_gltf.cpp appelle cgpng::encode. Sans zlib
        # (ENABLE_ZLIB est a Off sous Emscripten), elle rend une chaine vide : une
        # carte de normales seulement decodee n'est alors pas ecrite.
        ${PROJECT_SOURCE_DIR}/png_encoder.cpp
        ${PROJECT_SOURCE_DIR}/extracted_line.cpp
        # generateurs de geometrie (parameterized_shapes.cpp les reference tous)
        ${PROJECT_SOURCE_DIR}/surface_basic.cpp
        ${PROJECT_SOURCE_DIR}/surface_parametric.cpp
        ${PROJECT_SOURCE_DIR}/surface_implicit.cpp
        ${PROJECT_SOURCE_DIR}/surface_implicit_tandem.cpp
        ${PROJECT_SOURCE_DIR}/surface_implicit_pointcloud.cpp
        ${PROJECT_SOURCE_DIR}/voxels.cpp
        ${PROJECT_SOURCE_DIR}/voxels_menger_sponge.cpp
        ${PROJECT_SOURCE_DIR}/fractal.cpp
        # import + extrusion SVG
        ${PROJECT_SOURCE_DIR}/import_svg.cpp
        ${PROJECT_SOURCE_DIR}/extrude_contours.cpp
        # operations sur contours fermes (decalage, emprise, coins arrondis) :
        # requis par text_extrude.cpp et par les noeuds de plaque du graphe.
        ${PROJECT_SOURCE_DIR}/contour_ops.cpp
        # contours -> solide a arete profilee (chanfrein, biseau, conge)
        ${PROJECT_SOURCE_DIR}/extrude_profiled.cpp
        # bague de fraisure : requise par le noeud mesh.mounts du graphe.
        ${PROJECT_SOURCE_DIR}/countersink.cpp
        # emprise d'un maillage dans une tranche : requise par mesh.mounts, qui
        # mesure la matiere A LA HAUTEUR de la fixation et non sur toute la piece.
        ${PROJECT_SOURCE_DIR}/mesh_slab.cpp
        # slicing multi-maillages (cf. docs/mesh_slicing.md) : chainage des
        # segments + couches a trous. Voie sequentielle forcee sous EMSCRIPTEN (std::thread leve sans
        # -pthread). Requiert contour_ops.cpp (mode Nesting::Winding).
        ${PROJECT_SOURCE_DIR}/slice_linker.cpp
        ${PROJECT_SOURCE_DIR}/mesh_slicing.cpp
        ${PROJECT_SOURCE_DIR}/stroke_contours.cpp   # epaississement des traces, requis par import_svg
        # texte -> solide extrude. SEUL fichier du chantier « texte 3D » a
        # declarer ici : font.cpp, text_layout.cpp et bezier_flatten.cpp vivent
        # dans cgmath, dont le CMakeLists globe *.cpp sans branche EMSCRIPTEN.
        ${PROJECT_SOURCE_DIR}/text_extrude.cpp
        # image -> relief colore (quantification + vectorisation + extrusion)
        ${PROJECT_SOURCE_DIR}/image_region_pipeline.cpp   # tronc commun relief / pixel blocks
        ${PROJECT_SOURCE_DIR}/image_relief.cpp
        ${PROJECT_SOURCE_DIR}/image_pixel_blocks.cpp
        ${PROJECT_SOURCE_DIR}/image_vectorization.cpp
        ${PROJECT_SOURCE_DIR}/writer_svg.cpp     # WriterSVG, reference par image_vectorization.cpp
        ${PROJECT_SOURCE_DIR}/clipper.cpp
        ${PROJECT_SOURCE_DIR}/polygon2.cpp
        ${PROJECT_SOURCE_DIR}/polygon2_tesselation.cpp
        # profils de moulure partages (Profile2D) + extrusion profilee, et
        # primitives polygone -> maillage / balayage de profil : appelees par
        # cgarchi, que maker lie. Les omettre ici casse le lien de maker
        # (extrudeProfiledToMesh, extrudeToMesh...) -- « compile » et « lie »
        # sont deux affirmations distinctes.
        ${PROJECT_SOURCE_DIR}/profile2d.cpp
        ${PROJECT_SOURCE_DIR}/polygon_extrude.cpp
        ${PROJECT_SOURCE_DIR}/profile_sweep.cpp
        # L-systemes
        ${PROJECT_SOURCE_DIR}/lsystem.cpp
        ${PROJECT_SOURCE_DIR}/lsysteminit.cpp
        ${PROJECT_SOURCE_DIR}/lsrule.cpp
        # interface de parametrage + catalogue de formes
        ${PROJECT_SOURCE_DIR}/parameterized.cpp
        ${PROJECT_SOURCE_DIR}/parameterized_shapes.cpp
        ${PROJECT_SOURCE_DIR}/parametric_catalog.cpp
        ${PROJECT_SOURCE_DIR}/mesh_solidify.cpp      # option Extrude des formes parametriques
    )
else()
    file(GLOB SRC_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/*.cpp)
endif()
# Paths relative to cgmesh's own location so this works whether cgmesh is
# built from the repo-root CMakeLists or as a subproject of vecna/.
file(GLOB GLUTESS_SRC_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/glutess/*.c)
# extern/glutess/main.c est la demo de glutess et definit main : une
# bibliotheque ne fournit pas le main de l'executable qui la lie
# (test TU_glutess_main_probe).
list(FILTER GLUTESS_SRC_FILES EXCLUDE REGEX "/main\\.c$")
file(GLOB GLUTESS_HEADER_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/glutess/*.h)

# Clipper2 (Boost licence, vendored in extern/clipper2) : robust 2D polygon
# boolean ops (Union/Difference/Intersect) and offsets, used by cgmesh's contour
# operations (contour_ops, stroke_contours, import_svg, text_extrude, image
# relief) and by its consumers (cgarchi). Headers are included as
# "clipper2/clipper.h" (extern/ is on the include path below).
# Compiled straight into cgmesh (native + WASM) ; the SSE path is MSVC-x64-only
# so emcc skips it. -fexceptions (WASM) already set at the repo root.
# Boolean engine (Union/Difference) + offset (InflatePaths). rectclip and
# triangulation stay out of the build.
set(CLIPPER2_SRC_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/clipper2/clipper.engine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/clipper2/clipper.offset.cpp)
file(GLOB CLIPPER2_HEADER_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/clipper2/*.h)

# ufbx (MIT / domaine public, vendorise dans extern/ufbx) : lecteur FBX binaire
# et ASCII en un seul fichier C, consomme par mesh_io_fbx.cpp. Natif ET
# WebAssembly : maker lit le FBX par Mesh::load (noeud mesh.io.load).
set(UFBX_SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/ufbx/ufbx.c)
set(UFBX_HEADER_FILES ${CMAKE_CURRENT_SOURCE_DIR}/../../extern/ufbx/ufbx.h)

add_library(cgmesh STATIC ${HEADER_FILES} ${SRC_FILES} ${GLUTESS_HEADER_FILES} ${GLUTESS_SRC_FILES} ${CLIPPER2_SRC_FILES} ${CLIPPER2_HEADER_FILES} ${UFBX_SRC_FILES} ${UFBX_HEADER_FILES})
source_group("glutess" FILES ${GLUTESS_HEADER_FILES} ${GLUTESS_SRC_FILES})
source_group("ufbx" FILES ${UFBX_SRC_FILES} ${UFBX_HEADER_FILES})
source_group("clipper2" FILES ${CLIPPER2_SRC_FILES} ${CLIPPER2_HEADER_FILES})
target_include_directories(cgmesh PUBLIC ${PROJECT_SOURCE_DIR})
# extern/ en SYSTEM : les en-tetes tierces versionnees (clipper2, glutess) ne se
# corrigent pas ici, leurs diagnostics ne doivent donc pas se melanger aux
# notres. Sans cela -Wsuggest-destructor-override rend du bruit permanent sur
# clipper.engine.h, et un avertissement qu'on apprend a ignorer ne sert plus.
target_include_directories(cgmesh SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../extern)
target_link_libraries(cgmesh cgimg)

# Standard porte par la cible : cgmesh ne depend pas de CMAKE_CXX_STANDARD.
target_compile_features(cgmesh PUBLIC cxx_std_17)

# Avertissements portes par la cible, sans -Werror. Restreints au C++ : les
# sources C compilees dans cgmesh (glutess, zlib) sont tierces. Sous les
# generateurs Visual Studio, un niveau d'avertissement vaut pour tout le projet
# et s'applique donc aussi a ces sources ; leurs diagnostics sont comptes a part.
target_compile_options(cgmesh PRIVATE
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:GNU,Clang,AppleClang>>:-Wall;-Wextra>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:MSVC>>:/W4>)

# ---------------------------------------------------------------------------
#  EN-TETES PRECOMPILES
# ---------------------------------------------------------------------------
# 160 unites de traduction, dont 96 atteignent mesh.h -- lui-meme le plus gros
# poste de front-end du module. Chacune repayait l'analyse des memes en-tetes.
#
# La liste est volontairement COURTE : les quatre en-tetes standard omnipresents,
# plus les deux en-tetes du depot qui dominent. Un PCH qui embarque tout devient
# une dependance de tout : la moindre retouche de n'importe quel en-tete inclus
# invalide le PCH et reconstruit les 160 unites. Ici, seuls cgmath.h et mesh.h
# ont ce pouvoir -- et ils l'avaient deja, puisque presque tout les inclut.
#
# COMPILE_LANGUAGE:CXX est indispensable, pas decoratif : cette cible compile
# aussi du C (glutess, clipper2, zlib vendorise). Sans le garde, CMake pousserait
# des en-tetes C++ dans cl.exe /TC et le build casserait sur chacun d'eux.
target_precompile_headers(cgmesh PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:<vector$<ANGLE-R>>
    $<$<COMPILE_LANGUAGE:CXX>:<string$<ANGLE-R>>
    $<$<COMPILE_LANGUAGE:CXX>:<memory$<ANGLE-R>>
    $<$<COMPILE_LANGUAGE:CXX>:<optional$<ANGLE-R>>
    $<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/../cgmath/cgmath.h>
    $<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/mesh.h>
)

# tinygltf : options de compilation, en PUBLIC et non par fichier.
#
# Elles conditionnent l'initialiseur par defaut de membres de tinygltf::TinyGLTF
# (LoadImageData / WriteImageData pointent sur les fonctions stb ou sur nullptr).
# Une unite qui inclurait tiny_gltf.h sans elles definirait donc une AUTRE classe
# du meme nom : violation de la regle de definition unique, que le lien ne
# signale pas. PUBLIC parce que les consommateurs de cgmesh -- a commencer par la
# suite de tests, qui relit un GLB avec tinygltf -- incluent le meme en-tete.
#
# NO_STB_IMAGE / NO_STB_IMAGE_WRITE : cgmesh decode ses images avec cgimg, et
# vmeshes_io.cpp fournit ses propres rappels. NO_INCLUDE_JSON : nlohmann est
# vendorise sous extern/, l'en-tete doit etre inclus par l'appelant.
target_compile_definitions(cgmesh PUBLIC
    TINYGLTF_NO_STB_IMAGE
    TINYGLTF_NO_STB_IMAGE_WRITE
    TINYGLTF_NO_INCLUDE_JSON)

# std::thread (thickness, slicing and bar fusion parallelisation) needs pthread on Linux; Threads::Threads
# is a no-op on MSVC. Plain signature (matching the cgimg link above) propagates
# transitively, so consumers like the test exe link it too.
find_package(Threads REQUIRED)
target_link_libraries(cgmesh Threads::Threads)

if (ENABLE_OPENNURBS)
    if (NOT EXTERN_OPENNURBS AND DEFINED ENV{EXTERN_OPENNURBS})
        set(EXTERN_OPENNURBS "$ENV{EXTERN_OPENNURBS}")
    endif()

    if (NOT EXTERN_OPENNURBS)
        message(FATAL_ERROR "ENABLE_OPENNURBS is ON but EXTERN_OPENNURBS is not defined.")
    endif()
    
    if (NOT EXISTS "${EXTERN_OPENNURBS}/include")
        message(FATAL_ERROR "ENABLE_OPENNURBS is ON but EXTERN_OPENNURBS/include does not exist at ${EXTERN_OPENNURBS}/include")
    endif()

    target_compile_definitions(cgmesh PUBLIC CG_HAS_OPENNURBS)
    target_compile_definitions(cgmesh PRIVATE OPENNURBS_IMPORTS)
    target_include_directories(cgmesh PUBLIC ${EXTERN_OPENNURBS}/include)

    if (WIN32)
        target_link_libraries(cgmesh ${EXTERN_OPENNURBS}/lib/vc14x_x64/OpenNURBS.lib)
    elseif (UNIX)
        target_link_libraries(cgmesh ${EXTERN_OPENNURBS}/lib/linux_x64/libOpenNURBS.so)
    endif()
endif()

# lib3mf (.3mf) -- meme montage qu'OpenNURBS ci-dessus.
#
# Les bindings C++ sont des en-tetes AUTOGENERES au-dessus d'une API C, livres en
# deux variantes : Cpp/ (liaison implicite sur l'import lib) et CppDynamic/
# (chargement par LoadLibrary/dlopen). On prend l'IMPLICITE, cohérent avec les
# trois autres dependances binaires du depot ; CG_HAS_LIB3MF rend deja la
# fonctionnalite optionnelle a la compilation.
#
# include/ n'est PAS expose en PUBLIC : lib3mf n'apparait dans aucune signature de
# cgmesh (vmeshes_io_3mf.cpp est le seul consommateur), donc les applications n'ont
# pas a voir ses en-tetes. CG_HAS_LIB3MF reste PUBLIC pour que sinaia/sulina
# puissent conditionner leur catalogue de formats.
if (ENABLE_LIB3MF)
    if (NOT EXTERN_LIB3MF AND DEFINED ENV{EXTERN_LIB3MF})
        set(EXTERN_LIB3MF "$ENV{EXTERN_LIB3MF}")
    endif()

    if (NOT EXTERN_LIB3MF)
        message(FATAL_ERROR "ENABLE_LIB3MF is ON but EXTERN_LIB3MF is not defined.")
    endif()

    if (NOT EXISTS "${EXTERN_LIB3MF}/include")
        message(FATAL_ERROR "ENABLE_LIB3MF is ON but EXTERN_LIB3MF/include does not exist at ${EXTERN_LIB3MF}/include")
    endif()

    target_compile_definitions(cgmesh PUBLIC CG_HAS_LIB3MF)
    target_include_directories(cgmesh PRIVATE ${EXTERN_LIB3MF}/include/Bindings/Cpp)

    if (WIN32)
        if (NOT EXISTS "${EXTERN_LIB3MF}/lib/lib3mf.lib")
            message(FATAL_ERROR "ENABLE_LIB3MF is ON but ${EXTERN_LIB3MF}/lib/lib3mf.lib is missing.")
        endif()
        target_link_libraries(cgmesh ${EXTERN_LIB3MF}/lib/lib3mf.lib)
    elseif (UNIX)
        target_link_libraries(cgmesh ${EXTERN_LIB3MF}/lib/lib3mf.so)
    endif()
endif()

if (ENABLE_OCCT)
    target_compile_definitions(cgmesh PUBLIC CG_HAS_OCCT)

    if (WIN32)
        # Pre-built OCCT from cg_binaries (or a local extern dir) — there
        # is no apt equivalent on Windows. EXTERN_OCCT must point at a
        # directory containing include/ and lib/.
        if (NOT EXTERN_OCCT AND DEFINED ENV{EXTERN_OCCT})
            set(EXTERN_OCCT "$ENV{EXTERN_OCCT}")
        endif()
        if (NOT EXTERN_OCCT)
            message(FATAL_ERROR "ENABLE_OCCT is ON (Windows) but EXTERN_OCCT is not defined.")
        endif()
        if (NOT EXISTS "${EXTERN_OCCT}/include")
            message(FATAL_ERROR "EXTERN_OCCT/include does not exist at ${EXTERN_OCCT}/include")
        endif()

        target_include_directories(cgmesh PUBLIC ${EXTERN_OCCT}/include)

        # OCCT 8.0 consolidated the legacy TKSTEP/TKSTEPBase/TKSTEP209/
        # TKSTEPAttr libs into TKDESTEP (and TKIGES into TKDEIGES). The
        # cg_binaries Windows archive ships 8.0, so this list matches.
        set(_OCCT_LIBS
            TKernel
            TKMath
            TKG3d
            TKGeomBase
            TKGeomAlgo
            TKBRep
            TKTopAlgo
            TKBO
            TKMesh
            TKXSBase
            TKDE
            TKDESTEP
            TKDEIGES
        )
        foreach(_lib ${_OCCT_LIBS})
            target_link_libraries(cgmesh ${EXTERN_OCCT}/lib/${_lib}.lib)
        endforeach()
    elseif (UNIX)
        # apt-installed OCCT (libocct-foundation-dev, libocct-modeling-
        # data-dev, libocct-modeling-algorithms-dev, libocct-data-exchange-
        # dev). The Debian/Ubuntu packages ship a CMake config at
        # /usr/lib/x86_64-linux-gnu/cmake/opencascade/ that find_package
        # discovers automatically — no EXTERN_OCCT to manage.
        find_package(OpenCASCADE REQUIRED)
        target_include_directories(cgmesh PUBLIC ${OpenCASCADE_INCLUDE_DIR})

        # We deliberately AVOID linking ${OpenCASCADE_LIBRARIES} wholesale.
        # The apt-shipped CMake config propagates references to the Draw
        # test framework (TKDraw, TKDCAF, TKViewerTest, …) and to
        # libfontconfig via the imported targets' INTERFACE_LINK_LIBRARIES.
        # Those libs live in apt packages we don't otherwise need
        # (libocct-draw, libocct-visualization-dev, libfontconfig-dev) and
        # their .so symlinks aren't always shipped, so the link fails.
        # Picking the libs explicitly keeps the apt surface minimal and
        # mirrors how the Windows branch does it.
        #
        # OCCT 7.8 consolidated TKSTEP/TKSTEPBase/TKSTEP209/TKSTEPAttr
        # into TKDESTEP, and TKIGES into TKDEIGES. Older Ubuntus still
        # ship 7.6/7.7 with the legacy lib names.
        set(_OCCT_LIBS_LINUX
            TKernel TKMath
            TKG3d TKGeomBase TKGeomAlgo
            TKBRep TKTopAlgo TKBO TKShHealing
            TKMesh
            TKXSBase
        )
        if (DEFINED OpenCASCADE_VERSION AND OpenCASCADE_VERSION VERSION_GREATER_EQUAL 7.8)
            list(APPEND _OCCT_LIBS_LINUX TKDE TKDESTEP TKDEIGES)
        else()
            list(APPEND _OCCT_LIBS_LINUX TKSTEP TKSTEPBase TKSTEP209 TKSTEPAttr TKIGES)
        endif()
        # Link by absolute path (via OpenCASCADE_LIBRARY_DIR exposed by
        # find_package) — bypasses the imported targets, so their
        # over-eager INTERFACE_LINK_LIBRARIES are not pulled in.
        foreach(_lib ${_OCCT_LIBS_LINUX})
            target_link_libraries(cgmesh ${OpenCASCADE_LIBRARY_DIR}/lib${_lib}.so)
        endforeach()
    endif()
endif()

if (ENABLE_ONNX)
    if (NOT EXTERN_ONNXRUNTIME AND DEFINED ENV{EXTERN_ONNXRUNTIME})
        set(EXTERN_ONNXRUNTIME "$ENV{EXTERN_ONNXRUNTIME}")
    endif()
    if (NOT EXTERN_ONNXRUNTIME)
        message(FATAL_ERROR "ENABLE_ONNX is ON but EXTERN_ONNXRUNTIME is not defined.")
    endif()
    if (NOT EXISTS "${EXTERN_ONNXRUNTIME}/include")
        message(FATAL_ERROR "EXTERN_ONNXRUNTIME/include does not exist at ${EXTERN_ONNXRUNTIME}/include")
    endif()

    # CG_HAS_ONNX (PUBLIC) : la classe recon::OnnxDepthSource n'existe que sous ce
    # define ; PUBLIC pour que les consommateurs (reconstruction-cli) la voient aussi.
    target_compile_definitions(cgmesh PUBLIC CG_HAS_ONNX)
    target_include_directories(cgmesh PUBLIC ${EXTERN_ONNXRUNTIME}/include)
    if (WIN32)
        target_link_libraries(cgmesh ${EXTERN_ONNXRUNTIME}/lib/onnxruntime.lib)
    elseif (UNIX)
        target_link_libraries(cgmesh ${EXTERN_ONNXRUNTIME}/lib/libonnxruntime.so)
    endif()
endif()

if (ENABLE_POISSON)
    if (NOT EXISTS "${POISSONRECON_DIR}/Src/Reconstructors.h")
        message(FATAL_ERROR "ENABLE_POISSON: Reconstructors.h introuvable dans ${POISSONRECON_DIR}/Src")
    endif()
    # CG_HAS_POISSON (PUBLIC) : recon::PoissonReconstructor n'existe que sous ce define.
    # Les en-têtes PoissonRecon restent PRIVATE (cachés dans recon_surface_poisson.cpp).
    target_compile_definitions(cgmesh PUBLIC CG_HAS_POISSON)
    target_include_directories(cgmesh PRIVATE "${POISSONRECON_DIR}/Src")
    if (MSVC)
        # _HAS_STD_BYTE=0 : PoissonRecon fait `using namespace std` + inclut des en-têtes
        # Windows -> std::byte vs byte du SDK = "symbole ambigu". On désactive std::byte.
        target_compile_definitions(cgmesh PRIVATE _USE_MATH_DEFINES NOMINMAX _HAS_STD_BYTE=0)
        target_compile_options(cgmesh PRIVATE /bigobj)   # templates FEMTree volumineux
    endif()
endif()

if (ENABLE_ZLIB)
    # CG_HAS_ZLIB (PUBLIC) : gate nbt.{h,cpp}; PUBLIC so consumers that pull in
    # cgmesh.h (which includes nbt.h) see the same guard.
    target_compile_definitions(cgmesh PUBLIC CG_HAS_ZLIB)

    if (WIN32)
        # Windows has no system zlib, and OpenNURBS/OCCT ship as DLLs whose own
        # zlib is private (PE has no cross-module symbol interposition), so we
        # vendor-compile extern/zlib-1.3.2 straight into cgmesh (glutess pattern).
        if (NOT EXISTS "${ZLIB_DIR}/zlib.h")
            message(FATAL_ERROR "ENABLE_ZLIB is ON but zlib.h is not found at ${ZLIB_DIR}/zlib.h")
        endif()
        file(GLOB ZLIB_SRC_FILES CONFIGURE_DEPENDS ${ZLIB_DIR}/*.c)
        target_sources(cgmesh PRIVATE ${ZLIB_SRC_FILES})
        source_group("zlib" FILES ${ZLIB_SRC_FILES})
        # PRIVATE. C'etait PUBLIC parce que cgmesh.h tirait nbt.h, lequel inclut
        # zlib.h : les en-tetes zlib se retrouvaient sur le chemin d'inclusion des
        # 43 consommateurs du parapluie hors module. nbt.h est sorti du parapluie,
        # et les trois unites qui en ont besoin (nbt.cpp, voxels_import_nbt.cpp,
        # test/tu_cgmesh_nbt.cpp) l'incluent en direct.
        target_include_directories(cgmesh PRIVATE ${ZLIB_DIR})
        if (MSVC)
            # zlib uses fopen/strerror/etc.; silence the MSVC CRT deprecation noise.
            set_source_files_properties(${ZLIB_SRC_FILES} PROPERTIES
                COMPILE_DEFINITIONS "_CRT_SECURE_NO_WARNINGS;_CRT_NONSTDC_NO_DEPRECATE")
        endif()
    else()
        # Linux/Unix: link the SYSTEM zlib -- the SAME copy OpenNURBS and OCCT
        # already use. Vendoring a SECOND zlib put our inflate/deflate into the
        # ELF global symbol namespace: unprefixed it interposed over OpenNURBS'
        # bundled zlib (SEGFAULT loading .3dm); prefixing ours (Z_PREFIX) then left
        # OpenNURBS' decompression unable to resolve the zlib it needs (.3dm load
        # returned false). A single, shared system zlib removes the conflict
        # entirely and matches how this repo already consumes OCCT on Linux.
        # Requires the zlib1g-dev package on the build host (see build.yml).
        find_package(ZLIB REQUIRED)
        # PRIVATE, meme raison que la branche Windows ci-dessus.
        target_include_directories(cgmesh PRIVATE ${ZLIB_INCLUDE_DIRS})
        target_link_libraries(cgmesh ${ZLIB_LIBRARIES})
    endif()
endif()

install(TARGETS cgmesh DESTINATION .)
