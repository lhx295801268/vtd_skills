#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "VtdCore" for configuration "Release"
set_property(TARGET VtdCore APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdCore PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdCore.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdCore )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdCore "${_IMPORT_PREFIX}/lib/libVtdCore.a" )

# Import target "VtdMath" for configuration "Release"
set_property(TARGET VtdMath APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdMath PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdMath.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdMath )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdMath "${_IMPORT_PREFIX}/lib/libVtdMath.a" )

# Import target "VtdNetwork" for configuration "Release"
set_property(TARGET VtdNetwork APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdNetwork PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdNetwork.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdNetwork )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdNetwork "${_IMPORT_PREFIX}/lib/libVtdNetwork.a" )

# Import target "VtdToolkit" for configuration "Release"
set_property(TARGET VtdToolkit APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdToolkit PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdToolkit.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdToolkit )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdToolkit "${_IMPORT_PREFIX}/lib/libVtdToolkit.a" )

# Import target "VtdThreads" for configuration "Release"
set_property(TARGET VtdThreads APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdThreads PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdThreads.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdThreads )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdThreads "${_IMPORT_PREFIX}/lib/libVtdThreads.a" )

# Import target "VtdHdf5" for configuration "Release"
set_property(TARGET VtdHdf5 APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdHdf5 PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdHdf5.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdHdf5 )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdHdf5 "${_IMPORT_PREFIX}/lib/libVtdHdf5.a" )

# Import target "VtdCompression" for configuration "Release"
set_property(TARGET VtdCompression APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdCompression PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdCompression.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdCompression )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdCompression "${_IMPORT_PREFIX}/lib/libVtdCompression.a" )

# Import target "VtdEncryption" for configuration "Release"
set_property(TARGET VtdEncryption APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VtdEncryption PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libVtdEncryption.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS VtdEncryption )
list(APPEND _IMPORT_CHECK_FILES_FOR_VtdEncryption "${_IMPORT_PREFIX}/lib/libVtdEncryption.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
