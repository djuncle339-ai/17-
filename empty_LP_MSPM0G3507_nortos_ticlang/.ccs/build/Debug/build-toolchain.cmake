# ========================================================================================================
# DO NOT MODIFY: This file is system-owned by default - any manual changes will be overwritten on edits
#   to <project>/.ccs/project.json file unless user explicitly takes this file's ownership.
#
# This fragment-file is meant to specify the flags for each tool in this project's tool-chain.
#
# To take ownership of this file for making manual changes, set 'updateMakefilesAutomatically' to 'false'
#   in <project>/.ccs/project.json file.
#
# Notes:
#  * This file is expected to be source-controlled as part of the project
#  * This file is automatically updated on edits to <project>/.ccs/project.json file by default
#  * Avoid hardcoded absolute paths - use built-in variables and variables defined by referenced products/SDKs
#  * Add 'ccs_print_variable_map()' call anywhere in this fragment-file to inspect defined variables
#  * Paths must use forward slashes on all platforms
#
# @system-owned-by-default
# ========================================================================================================


# Enable the SysConfig tool for this project's tool-chain, optionally listing any additional tool flags
#
# Notes:
#  * Avoid hardcoded absolute paths - use variables defined in '<project>/.ccs/build/<build-config>/build-setup.cmake'
#  * Paths must use forward slashes on all platforms
#
ccs_enable_sysconfig_tool(
    "--output" "."
    "--product" "${COM_TI_MSPM0_SDK_INSTALL_DIR}/.metadata/product.json"
    "--compiler" "ticlang"
)


# Enable the Compiler tool for this project's tool-chain, optionally listing any additional tool flags
#
# Notes:
#  * Avoid hardcoded absolute paths - use variables defined in '<project>/.ccs/build/<build-config>/build-setup.cmake'
#  * Paths must use forward slashes on all platforms
#
ccs_enable_compiler_tool(
    "-I${CCS_PROJECT_ROOT}"
    "-I${CCS_PROJECT_BUILD_DIR}"
    "-O2"
    "@device.opt"
    "-I${COM_TI_MSPM0_SDK_INSTALL_DIR}/source/third_party/CMSIS/Core/Include"
    "-I${COM_TI_MSPM0_SDK_INSTALL_DIR}/source"
    "-mcpu=cortex-m0plus"
    "-march=thumbv6m"
    "-mfloat-abi=soft"
    "-mthumb"
    "-Wall"
    "-g"
)


# Enable the Linker tool for this project's tool-chain, optionally listing any additional tool flags
#
# Notes:
#  * Avoid hardcoded absolute paths - use variables defined in '<project>/.ccs/build/<build-config>/build-setup.cmake'
#  * Paths must use forward slashes on all platforms
#
ccs_enable_linker_tool(
    "-Wl,-ldevice.cmd.genlibs"
    "-Wl,-i${COM_TI_MSPM0_SDK_INSTALL_DIR}/source"
    "-Wl,-i${CCS_PROJECT_ROOT}"
    "-Wl,-i${CCS_PROJECT_BUILD_DIR}/syscfg"
    "-Wl,--rom_model"
    "-Wl,--warn_sections"
    "-Wl,-i${CCS_COMPILER_ROOT}/lib"
    "-Wl,-llibc.a"
    "-Wl,-i${CCS_PROJECT_BUILD_DIR}"
)


