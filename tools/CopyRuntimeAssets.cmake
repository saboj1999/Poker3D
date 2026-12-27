cmake_minimum_required(VERSION 3.22)
# Gunther's CAT1 cache, source manifest and RGB/spec atlas are a matched
# authorized runtime set; never overwrite any of them from either source tree.
if(NOT IS_DIRECTORY "${ENGINE_ASSETS}" OR NOT IS_DIRECTORY "${GAME_ASSETS}" OR NOT DEFINED DEST OR "${DEST}" STREQUAL "")
  message(FATAL_ERROR "CopyRuntimeAssets needs ENGINE_ASSETS, GAME_ASSETS and DEST.")
endif()
set(cat_paths
  "models/room-cat/poker-cat-poses.bin"
  "models/room-cat/cat-pose-manifest.json"
  "textures/poker-cat-atlas.png")
set(cat_hashes
  "2e0041919f3320d2d8bef4c57c076c1360077c4ea3799c0a15cc8b1ad1866a59"
  "1890d1e2cb5c2e79ba4ae1ce0eef43e00e96cb19f305e38b2051d331b2a5bbda"
  "a477fc5400b37832dd0f5fcfa667a683961ded1f1928bcc390fe74154d923db1")
function(check_cat)
  foreach(i RANGE 0 2)
    list(GET cat_paths ${i} path)
    list(GET cat_hashes ${i} expected)
    if(EXISTS "${DEST}/${path}")
      file(SHA256 "${DEST}/${path}" actual)
      if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Gunther runtime mismatch: ${path}. Stage exact authorized compact v059 runtime assets (expected SHA256 ${expected}) before rebuilding. Existing file was not changed.")
      endif()
    endif()
  endforeach()
endfunction()
check_cat()
# Preserve the original engine-then-game overwrite order even if both files
# have identical timestamps (file(COPY) alone may skip such an override).
function(copy_tree source)
  file(GLOB_RECURSE entries LIST_DIRECTORIES true RELATIVE "${source}" "${source}/*")
  foreach(relative IN LISTS entries)
    string(TOLOWER "${relative}" normalized)
    if(normalized IN_LIST cat_paths)
      continue()
    endif()
    if(IS_DIRECTORY "${source}/${relative}")
      file(MAKE_DIRECTORY "${DEST}/${relative}")
    else()
      get_filename_component(parent "${DEST}/${relative}" DIRECTORY)
      file(MAKE_DIRECTORY "${parent}")
      file(COPY_FILE "${source}/${relative}" "${DEST}/${relative}" ONLY_IF_DIFFERENT)
    endif()
  endforeach()
endfunction()
copy_tree("${ENGINE_ASSETS}")
copy_tree("${GAME_ASSETS}")
check_cat()
if(NOT EXISTS "${DEST}/textures/poker-cat-atlas.png" OR NOT EXISTS "${DEST}/models/room-cat/poker-cat-poses.bin" OR NOT EXISTS "${DEST}/models/room-cat/cat-pose-manifest.json")
  message(STATUS "Gunther runtime not fully staged: source-only build is allowed; install the exact authorized compact cache, manifest and atlas before casino playtest packaging.")
endif()
