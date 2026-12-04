# ========================================================================================================
# DO NOT MODIFY: This file is system-owned by default - any manual changes will be overwritten on edits
#   to <project>/.ccs/project.json file unless user explicitly takes this file's ownership.
#
# This fragment-file is meant to declare this project's source-folders, external source-files,
#   and source-files to be excluded from build. All these declarations are optional.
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


# Optional list of source-folder paths, within the project, to be searched for buildable source-files. 
#  If not specified, only the root-folder would be searched. Folders not listed, would be excluded from build.
#
# Notes:
#  * Specified paths must be relative to project-root - e.g. "src" or "." for the project-root itself
#  * To search a folder recursively, append '/**' to its relative path - e.g. "src/**"
#  * Do not specify "./**", as that would search all build-directories as well
#  * Paths must use forward slashes on all platforms
#
ccs_set_source_folders(
    "."
)


# Optional list of external source-files/source-folders, referenced from outside the project - e.g. from an external compiler/product/SDK.
#
# Notes:
#  * Specified paths must be absolute
#  * Avoid hardcoded absolute paths - use variables defined in '<project>/.ccs/build/<build-config>/build-setup.cmake'
#  * Paths must use forward slashes on all platforms
#
ccs_set_external_resources(
)


# Optional list of source-files/source-folders to be excluded from build.
#
# Notes:
#  * Specified paths must exactly match the relative paths of project source-files, or the absolute paths of external source-files
#  * Paths must use forward slashes on all platforms
#
ccs_set_excluded_resources(
)
