
    # takes dependencies after the target
    function(t3_mirrored_target_link_libraries TARGET SCOPE)
        if (${ARGC} LESS 3)
            message(FATAL_ERROR "expected a target, scope and at least one dependency")
        endif()
        if (NOT TARGET ${TARGET}_headers AND NOT TARGET ${TARGET})
            message("WARNING: ${TARGET} has no headers or impl lib")
            return()
        elseif (NOT TARGET ${DEPENDENCY}_headers AND NOT TARGET ${DEPENDENCY})
            message("WARNING: ${DEPENDENCY} has no headers or impl lib")
            return()
        endif()
        # library should depend on its own header
        target_link_libraries(${TARGET} ${SCOPE} ${TARGET}_headers)
        foreach(DEPENDENCY IN LISTS ARGN)
            if (DEPENDENCY MATCHES ".*_headers")
                message(FATAL_ERROR "should not use headers with t3_mirrored_target_link_libraries")
            endif()
            # note, it would be nice to only add the dependency if it exists, but we do
            # not necessarily add libraries in reverse dependency order, so we do this
            # unconditionally, so this function should only be passed dependencies that
            # have headers, or link will fail with a missing library -lfoo_headers
            if (TARGET ${TARGET}_headers AND TARGET ${DEPENDENCY}_headers)
                target_link_libraries(${TARGET}_headers ${SCOPE} ${DEPENDENCY}_headers)
            endif()
            if (TARGET ${TARGET} AND TARGET ${DEPENDENCY})
                target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY})
            endif()
        endforeach()
    endfunction()


    function(t3_add_headers_library target)
        if (NOT TARGET ${target}_headers)
            log("adding headers lib: ${target}_headers")
            add_library(${target}_headers INTERFACE)
            
            if (ARGV1)
                set(h_list ${ARGV1})
                log("  adding additional header files: ${h_list}")
            else()
                set(h_list "")
            endif()
            unpack(h_list)
            # list(PREPEND h_list $ENV{T3_SRC_DIR}/core.h)
            # set(src_list $ENV{T3_SRC_DIR}/core.h)
            # if(${ARGC} GREATER 1)
            #     list(APPEND src_list ${ARGV1})
            # endif()
            
            foreach (src IN LISTS h_list)
                log("  adding source file: ${src}")
            endforeach()

            target_sources(${target}_headers INTERFACE ${h_list})
            log("adding include dir: ${CMAKE_CURRENT_LIST_DIR}/include")
            target_include_directories(${target}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/include)
        endif()
    endfunction()


    # create an INTERFACE library named target, and define LIB_TARGET=1 (upper case) as a compile option
    # and make it dependent on a pre-existing corresponding _headers library
    # optional arg NOFLAG will skip the LIB_TARGET definition
    function(t3_add_impl_library target src_list)
        if (NOT TARGET ${target})
            log("adding impl lib: ${target}")
            add_library(${target} INTERFACE)
            string(TOUPPER ${target} TARGET_UPPER)

            # log("ARGC: ${ARGC}")
            # log("ARGV: ${ARGV}")
            # log("ARGV0: ${ARGV0}")
            # log("ARGV1: ${ARGV1}")
            # log("ARGV2: ${ARGV2}")

            unpack(src_list)
            # list(PREPEND src_list $ENV{T3_SRC_DIR}/core.c)
            foreach (src IN LISTS src_list)
                log("  adding source file: ${src}")
            endforeach()
            target_sources(${target} INTERFACE ${src_list})
            target_compile_definitions(${target} INTERFACE LIB_${TARGET_UPPER}=1)

            if (ARGV2)
                set(lib_list ${ARGV2})
                log("adding additional link libs: ${lib_list}")
            else()
                set(src_list "")
            endif()

            unpack(lib_list ${lib_list})
            list(PREPEND lib_list t3_core)
            list(PREPEND lib_list ${target}_headers)
            foreach (lib IN LISTS lib_list)
            log("  adding link lib: ${lib}")
            endforeach()
            target_link_libraries(${target} INTERFACE ${lib_list})
        endif()
    endfunction()

    # create an INTERFACE library named target along with associated header, and define LIB_TARGET=1 (upper case) as a compile option
    # optional arg NOFLAG will skip the LIB_TARGET definition
    function(t3_add_library target)
        add_library(${target}_headers INTERFACE)
        t3_add_impl_library(${target} ${ARGN})
    endfunction()

