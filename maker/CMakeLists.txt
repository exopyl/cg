# ---------------------------------------------------------------------------
# maker : application web consommatrice du module WebAssembly de cgwasm/.
#
# Rien ne se compile ici : maker_web assemble dans maker/web/ ce que le serveur
# de developpement sert -- le module et les ressources par defaut des pages. Le
# serveur ne sert que maker/web/, d'ou des copies ; la SOURCE de chacune reste
# unique, dans cgwasm/dist/ ou test/data/. Cf. maker/ANALYSE.md.
# ---------------------------------------------------------------------------

set(MAKER_WEB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/web")

# GABARITS de pages (template.html). Un gabarit decrit une page entiere -- le
# graphe qu'elle evalue, les parametres qu'elle expose, ses sources de fichier --
# et rien d'autre ne distingue deux pages templatees.
#
# Meme raison de copier que pour les ressources de maker_web ci-dessous : le
# serveur ne sert que maker/web/. Mais il y a ici un motif de PLUS, qui n'existe
# pas pour l'image ni pour les polices -- un gabarit contient un DOCUMENT DE GRAPHE,
# donc quelque chose qui peut etre FAUX : un type de noeud renomme, un port qui a
# change d'indice, un parametre disparu. Le garder sous test/data/ le met a portee
# de la suite de tests, qui le relit et l'evalue reellement
# (tu_cggraph_template.cpp). Une copie servie au navigateur ne se teste pas.
#
# Une regle par fichier, qui DEPEND de sa source : ajouter ou modifier un gabarit
# suffit a le recopier, sans toucher au C++.
file(GLOB MAKER_TEMPLATES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/test/data/templates/*.json")
set(MAKER_TEMPLATE_OUTPUTS "")
foreach(tpl ${MAKER_TEMPLATES})
    get_filename_component(tpl_name "${tpl}" NAME)
    set(tpl_out "${MAKER_WEB_DIR}/data/templates/${tpl_name}")
    add_custom_command(OUTPUT "${tpl_out}"
        COMMAND ${CMAKE_COMMAND} -E make_directory
                "${MAKER_WEB_DIR}/data/templates"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${tpl}" "${tpl_out}"
        DEPENDS "${tpl}"
        COMMENT "Copie du gabarit ${tpl_name} dans maker/web/data/templates/")
    list(APPEND MAKER_TEMPLATE_OUTPUTS "${tpl_out}")
endforeach()
if (MAKER_TEMPLATE_OUTPUTS)
    add_custom_target(maker_templates ALL DEPENDS ${MAKER_TEMPLATE_OUTPUTS})
endif()

# Catalogue de polices propose par la page « Texte 3D » : elle ouvre sur la
# police par defaut (catalogue.json / "default") plutot que sur un viewer vide,
# et son selecteur offre les autres -- l'utilisateur reste libre d'importer la
# sienne. Source unique dans test/data/, copie en artefact de build.
#
# ⚠ Deposer une police dans test/data/fonts/ la REDISTRIBUE : ce glob la sert au
# navigateur. Seules des licences qui l'autorisent (OFL 1.1, Apache 2.0, domaine
# public) ont leur place la, et licenses/ doit porter le texte correspondant --
# l'OFL 1.1 l'exige. Cf. test/data/fonts/CREDITS.md.
#
# GLOB et non liste explicite : ajouter une police ne doit toucher QUE
# test/data/fonts/ (le fichier + son entree dans catalogue.json). Le prix est le
# prix habituel du glob -- il est evalue a la CONFIGURATION, donc une police
# ajoutee sans reconfigurer ne sera pas copiee.
file(GLOB MAKER_FONT_FILES CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/test/data/fonts/*.ttf"
     "${CMAKE_SOURCE_DIR}/test/data/fonts/*.otf"
     "${CMAKE_SOURCE_DIR}/test/data/fonts/*.ttc"
     "${CMAKE_SOURCE_DIR}/test/data/fonts/*.otc")

# Les copies se font a CHAQUE build et comparent les contenus, jamais les dates :
# maker/web/maker.js et maker.wasm sont suivis par git, donc un fichier restaure
# parait plus recent que le module dont il differe.
#
# Le chemin de rose.svg doit correspondre au champ `default` de
# test/data/templates/svg.json ("data/svg/rose.svg"), resolu depuis la racine
# servie.
#
# copy_if_different accepte plusieurs sources pour un dossier destination, et
# non copy_directory_if_different : celui-la demande CMake 3.26 quand la racine
# n'exige que 3.18.4.
add_custom_target(maker_web ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "${MAKER_WEB_DIR}/data/svg"
            "${MAKER_WEB_DIR}/data/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:maker>"
            "$<TARGET_FILE_DIR:maker>/maker.wasm"
            "${MAKER_WEB_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/test/data/gothic-window-instance.json"
            "${CMAKE_SOURCE_DIR}/test/data/jpg/joconde.jpg"
            "${MAKER_WEB_DIR}/data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/test/data/svg/rose.svg"
            "${MAKER_WEB_DIR}/data/svg"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${MAKER_FONT_FILES}
            "${CMAKE_SOURCE_DIR}/test/data/fonts/catalogue.json"
            "${MAKER_WEB_DIR}/data/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/test/data/fonts/licenses"
            "${MAKER_WEB_DIR}/data/fonts/licenses"
    COMMENT "Assemblage de maker/web/ : module et ressources par defaut"
    VERBATIM)
add_dependencies(maker_web maker)
if (TARGET maker_templates)
    add_dependencies(maker_web maker_templates)
endif()
