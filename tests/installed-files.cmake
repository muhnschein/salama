file(REMOVE_RECURSE "${WORK_DIR}")
execute_process(
    COMMAND ${CMAKE_COMMAND} --install ${BUILD_DIR} --prefix ${WORK_DIR}
    OUTPUT_QUIET
    ERROR_VARIABLE errors
    RESULT_VARIABLE status)
if(NOT status EQUAL 0)
    message(FATAL_ERROR "install failed (${status}): ${errors}")
endif()

set(share "${WORK_DIR}/share/${NAME}")
foreach(wanted qml/harbour-salama.qml art/logo.png art/cover/halftone.png art/tutorial)
    if(NOT EXISTS "${share}/${wanted}")
        message(FATAL_ERROR "${wanted} is not installed")
    endif()
endforeach()
if(EXISTS "${share}/art/store")
    message(FATAL_ERROR "art/store is installed: store pictures, never shown in the app")
endif()
file(REMOVE_RECURSE "${WORK_DIR}")
