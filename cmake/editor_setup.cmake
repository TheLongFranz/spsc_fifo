include_guard(GLOBAL)

configure_file("${CMAKE_CURRENT_LIST_DIR}/vscode/settings.json.in"
               "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)