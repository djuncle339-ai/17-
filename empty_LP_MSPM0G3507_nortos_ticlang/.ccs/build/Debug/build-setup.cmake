# ========================================================================================================
# DO NOT MODIFY: This file is system-owned by default - any manual changes will be overwritten on edits
#   to <project>/.ccs/project.json file unless user explicitly takes this file's ownership.
#
# This fragment-file is meant to declare this project's name, compiler, external package dependencies,
#   and referenced workspace projects. It may also define project-scope variables to be referenced by other
#   fragment-files in this project.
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


# Project name [optional] - if undefined, defaults to project's root-folder name
#
# set(CCS_PROJECT_NAME "empty_LP_MSPM0G3507_nortos_ticlang")


# Project's main build-artifact name
#
set(CCS_BUILD_ARTIFACT_NAME "${CCS_PROJECT_NAME}.out")


# Compiler dependency
#
# Notes:
#  * Omit the version argument or use the string "latest" to bind to the latest available version of the compiler
#  * For any compiler, the root-variable alias 'CCS_COMPILER_ROOT' is declared automatically
#
ccs_declare_compiler_dependency(ARM CLANG "4.0.2.LTS")


# External product/SDK dependencies
#
# Notes:
#  * Omit the version argument or use the string "latest" to bind to the latest available version of a package
#  * Optionally, declare a root-variable alias, to reference the package by a shorter variable
#  * For SysConfig dependency, the root-variable alias 'SYSCONFIG_ROOT' is declared automatically
#
ccs_declare_product_dependency(MSPM0-SDK "2.11.0.07")
ccs_declare_product_dependency(sysconfig "1.26.2")


