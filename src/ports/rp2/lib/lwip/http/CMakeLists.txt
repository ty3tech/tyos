
beginsection("PORTS_RP2_LIB_LWIP_HTTP")

t3_create_lib(LIB_PREFIX rp2 LIB_NAME lwip_http_client)

t3_add_include_paths(rp2_lwip_http_client INTERFACE 
    ${PICO_SDK_PATH}/lib/lwip/src/include
    ${PICO_SDK_PATH}/src/rp2_common/pico_lwip/include
)
t3_add_include_paths(rp2_lwip_http_client INTERFACE ${CMAKE_CURRENT_LIST_DIR}/../inc)


endsection()
