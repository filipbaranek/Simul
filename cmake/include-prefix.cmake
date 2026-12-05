# Headers live in libs/<lib>/include/<feature>/ but are included as <simul/<lib>/<feature>/...>, so
# they can't clash with another project's headers of the same name
# The prefix exists only in the build tree, as a symlink to the library's include folder. Each library
# gets its own root, so a target sees only the headers of the libraries it links.
function(simul_include_prefix target name)
    set(root ${CMAKE_CURRENT_BINARY_DIR}/prefixed-include)
    file(MAKE_DIRECTORY ${root}/simul)
    file(CREATE_LINK ${CMAKE_CURRENT_SOURCE_DIR}/include ${root}/simul/${name} SYMBOLIC)
    target_include_directories(${target} PUBLIC ${root})
endfunction()
