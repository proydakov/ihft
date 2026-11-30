# manual example apps

if(IHFT_BUILD_TOML)
    ihft_add_examples(toml_demo toml_demo.cpp)
    target_link_libraries(toml_demo tomlplusplus::tomlplusplus)
endif()

ihft_add_examples(misc_config_helper_demo config_helper_demo.cpp)
target_link_libraries(misc_config_helper_demo ihft_misc)

ihft_add_examples(misc_sigaction_demo sigaction_demo.cpp)
